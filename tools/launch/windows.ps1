#Requires -Version 5.1
[CmdletBinding()]
param()
$ErrorActionPreference = 'Stop'
$project = (Get-Item -LiteralPath (Join-Path $PSScriptRoot '..\..')).FullName
$port = 46172
if ($env:SAO_LAUNCH_PORT) {
    if (-not [int]::TryParse($env:SAO_LAUNCH_PORT, [ref]$port) -or $port -lt 1024 -or $port -gt 65535) {
        throw 'SAO_LAUNCH_PORT 需要是 1024 到 65535 的端口号。'
    }
}

function Get-GameEngine {
    $arch = $env:PROCESSOR_ARCHITECTURE
    if ($env:PROCESSOR_ARCHITEW6432) { $arch = $env:PROCESSOR_ARCHITEW6432 }
    $suffix = switch ($arch) {
        'ARM64' { 'windows_arm64.exe.zip' }
        'AMD64' { 'win64.exe.zip' }
        'x86'   { 'win32.exe.zip' }
        default { throw "未识别的 Windows 架构 $arch" }
    }
    $install = $env:SAO_GODOT_DIR
    if (-not $install) { $install = Join-Path $env:LOCALAPPDATA 'SAO\Godot\4.8-rc1' }
    $zipName = "Godot_v4.8-rc1_$suffix"
    $exeName = [IO.Path]::GetFileNameWithoutExtension($zipName)
    $exe = Join-Path $install $exeName
    if (Test-Path -LiteralPath $exe -PathType Leaf) { return $exe }

    $null = [IO.Directory]::CreateDirectory($install)
    $work = Join-Path $install ([Guid]::NewGuid().ToString('N'))
    $null = [IO.Directory]::CreateDirectory($work)
    try {
        Write-Host "首次启动，正在下载 SAO 专用 Godot 4.8 RC1……"
        $uri = "https://github.com/godotengine/godot-builds/releases/download/4.8-rc1/$zipName"
        $archive = Join-Path $work $zipName
        [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
        $ProgressPreference = 'SilentlyContinue'
        Invoke-WebRequest -Uri $uri -UseBasicParsing -OutFile $archive
        $digests = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'release.json') -Raw -Encoding UTF8 | ConvertFrom-Json
        if ((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash -ne $digests.$suffix) {
            throw "Godot 压缩包校验失败。请重新启动。"
        }
        Expand-Archive -LiteralPath $archive -DestinationPath $work
        $binary = Get-ChildItem -LiteralPath $work -Recurse -File | Where-Object Name -eq $exeName | Select-Object -First 1
        if (-not $binary) { throw "压缩包中未找到 $exeName" }
        [IO.File]::WriteAllText((Join-Path $install '_sc_'), '')
        Move-Item -LiteralPath $binary.FullName -Destination $exe
    }
    finally { Remove-Item -LiteralPath $work -Recurse -Force }
    return $exe
}

function Test-PortFree([int]$number) {
    $probe = [Net.Sockets.TcpListener]::new([Net.IPAddress]::Loopback, $number)
    try {
        $probe.Server.ExclusiveAddressUse = $true
        $probe.Start()
        return $true
    }
    catch [Net.Sockets.SocketException] {
        if ($_.Exception.SocketErrorCode -in 'AddressAlreadyInUse','AccessDenied') { return $false }
        throw
    }
    finally { $probe.Stop() }
}

function Get-PortOwners([int]$number) {
    Get-NetTCPConnection -LocalPort $number -State Listen -ErrorAction SilentlyContinue |
        Where-Object { $_.LocalAddress -in '127.0.0.1','0.0.0.0','::' } |
        Select-Object -ExpandProperty OwningProcess -Unique
}

function Clear-GamePort([int]$number) {
    if (Test-PortFree $number) { return }
    $owners = @(Get-PortOwners $number)
    if (-not $owners.Count) { throw "端口 $number 正被占用或已被系统保留，无法识别监听进程。" }
    foreach ($owner in $owners) {
        if ($owner -le 4 -or $owner -eq $PID) { throw "无法关闭系统进程 $owner 占用的端口 $number。" }
        if (@(Get-PortOwners $number) -notcontains $owner) { continue }
        $old = Get-Process -Id $owner -ErrorAction SilentlyContinue
        if (-not $old) { continue }
        Write-Host "正在释放端口 $number，PID $owner ($($old.ProcessName))。"
        if ($old.CloseMainWindow()) { $null = $old.WaitForExit(3000) }
        if (-not $old.HasExited -and @(Get-PortOwners $number) -contains $owner) {
            $old.Kill()
            $null = $old.WaitForExit(3000)
        }
    }
    $deadline = [DateTime]::UtcNow.AddSeconds(3)
    do {
        if (Test-PortFree $number) { return }
        Start-Sleep -Milliseconds 150
    } while ([DateTime]::UtcNow -lt $deadline)
    throw "端口 $number 尚未释放。"
}

$lock = [Threading.Mutex]::new($false, 'Local\SAO-Godot48-DesktopLauncher')
$locked = $false
try {
    try { $locked = $lock.WaitOne([TimeSpan]::FromMinutes(10)) }
    catch [Threading.AbandonedMutexException] { $locked = $true }
    if (-not $locked) { throw '另一个 SAO 启动器仍在工作。' }
    $engine = Get-GameEngine
    $import = Start-Process -FilePath $engine -WorkingDirectory $project -ArgumentList '--headless','--path','.','--import' -Wait -PassThru
    if ($import.ExitCode -ne 0) { throw "Godot 资源导入失败，退出码 $($import.ExitCode)。" }
    Clear-GamePort $port
    $game = Start-Process -FilePath $engine -WorkingDirectory $project -ArgumentList '--path','.','--',("--sao-instance-port=$port") -PassThru
    $deadline = [DateTime]::UtcNow.AddSeconds(90)
    do {
        if ($game.HasExited) { throw "SAO 启动失败，退出码 $($game.ExitCode)。" }
        if (@(Get-PortOwners $port) -contains $game.Id) {
            Write-Host "SAO 已启动，PID $($game.Id)，本机端口 $port。"
            return
        }
        Start-Sleep -Milliseconds 200
    } while ([DateTime]::UtcNow -lt $deadline)
    if (-not $game.HasExited) { $game.Kill() }
    throw "游戏在规定时间内未监听端口 $port。"
}
finally {
    if ($locked) { $lock.ReleaseMutex() }
    $lock.Dispose()
}

extends Node

# Small locally synthesized spell voices. Cached PCM clips work offline on a clean install.
var clips: Array[AudioStreamWAV]=[]
var voices: Array[AudioStreamPlayer]=[]
var cursor:=0
var muted:=false

func build() -> void:
	var tones: Array=[160,730,320,522,82,96,221,660,370]
	var rng:=RandomNumberGenerator.new()
	rng.seed=482
	for k in tones.size():
		var clip:=AudioStreamWAV.new()
		var rate:=22050
		var duration:=.65 if k in [4,5,8] else .37
		var buffer:=PackedByteArray()
		buffer.resize(roundi(rate*duration)*2)
		var phase:=0.
		var filtered:=0.
		for i in buffer.size()/2:
			var t:=float(i)/rate
			var u:=t/duration
			var f:float=tones[k]*lerpf(1.68,.6,u)
			phase+=TAU*f/rate
			filtered=lerpf(filtered,rng.randf_range(-1.,1.),.25)
			var note:=sin(phase)*.57+sin(phase*1.501)*.20+filtered*(.85 if k in [0,2,4,6,8] else .21)
			buffer.encode_s16(i*2,roundi(note*minf(1.,t/.014)*pow(1.-u,2)*12300.))
		clip.format=AudioStreamWAV.FORMAT_16_BITS
		clip.mix_rate=rate
		clip.data=buffer
		clips.append(clip)
	for k in 6:
		var voice:=AudioStreamPlayer.new()
		add_child(voice)
		voice.volume_db=-8
		voices.append(voice)

func play(slot:int) -> void:
	if muted:
		return
	var voice:=voices[cursor%voices.size()]
	cursor+=1
	voice.pitch_scale=1.
	voice.volume_db=-8
	voice.stream=clips[slot]
	voice.play()

func _exit_tree() -> void:
	for voice in voices:
		if is_instance_valid(voice):
			voice.stop()
			voice.stream=null

func menu_click() -> void:
	if muted or voices.is_empty(): return
	var voice:=voices[cursor%voices.size()]
	cursor+=1
	voice.stream=clips[3]
	voice.pitch_scale=2.1
	voice.volume_db=-18
	voice.play()

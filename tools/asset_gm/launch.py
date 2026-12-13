"""Open the SAO asset workspace, reusing only a matching local service."""
import json
import os
import sys
import webbrowser
from urllib.error import URLError
from urllib.request import urlopen

from catalog import ROOT
import server


def launch():
    port = int(os.environ.get("SAO_GM_PORT", "46173"))
    if not 1 <= port <= 65535:
        raise ValueError("端口需在 1 至 65535 之间")
    url = "http://127.0.0.1:%d/" % port
    show = os.environ.get("SAO_GM_NO_OPEN") != "1"
    try:
        with urlopen(url + "api/identity", timeout=2) as response:
            identity = json.load(response)
    except (OSError, URLError, ValueError):
        identity = {}
    if identity.get("project") == "sao-asset-gm" and identity.get("root") == str(ROOT):
        url += "screening/" if identity.get("screening") else ""
        print("SAO 资产 GM 已启动  " + url, flush=True)
        if show:
            webbrowser.open(url)
        return
    sys.argv[1:] = ["--port", str(port)] + (["--open"] if show else [])
    server.main()


if __name__ == "__main__":
    try:
        launch()
    except KeyboardInterrupt:
        pass
    except (OSError, ValueError) as err:
        sys.exit("GM 启动失败，请检查端口或设置 SAO_GM_PORT。 " + str(err))

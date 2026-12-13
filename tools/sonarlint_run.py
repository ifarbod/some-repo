"""Headless SonarLint run: drives sonarlint-ls.jar over stdio with a minimal LSP client.

Usage: python tools/sonarlint_run.py [file.cpp]

Prerequisites (see TOOLING.md): the SonarLint VS Code extension installed in
~/.vscode-insiders/extensions, a JDK, and a compilation database with Windows
paths whose standard the CFamily analyzer supports (C++23, not C++26).
"""
import json
import os
import pathlib
import queue
import subprocess
import sys
import threading
import time

HOME = os.path.expanduser("~")
EXT = os.path.join(HOME, ".vscode-insiders", "extensions", "sonarsource.sonarlint-vscode-5.7.0-win32-x64")
JAVA = os.path.join(HOME, "AppData", "Local", "Programs", "Eclipse Adoptium", "jdk-25.0.3.9-hotspot", "bin", "java.exe")
LS = os.path.join(EXT, "server", "sonarlint-ls.jar")
AN = os.path.join(EXT, "analyzers")
CFAM = os.path.join(HOME, ".vscode-insiders", "extensions", "sonarsource.sonarlint_ondemand-analyzers",
                    "sonar-cfamily-plugin", "6.78.0.96395", "sonarcfamily.jar")
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TARGET = os.path.abspath(sys.argv[1]) if len(sys.argv) > 1 else os.path.join(ROOT, "src", "ib", "core", "str.cpp")
LOG = os.path.join(ROOT, "build", "logs", "sonarlint-ls.log")

names = ["sonargo.jar", "sonarjava.jar", "sonarjavasymbolicexecution.jar", "sonarjs.jar", "sonarphp.jar",
         "sonarpython.jar", "sonarhtml.jar", "sonarxml.jar", "sonartext.jar", "sonariac.jar",
         "sonarlintomnisharp.jar"]
analyzers = [os.path.join(AN, n) for n in names if os.path.exists(os.path.join(AN, n))]
analyzers.append(CFAM)

proc = subprocess.Popen([JAVA, "-jar", LS, "-stdio", "-analyzers"] + analyzers,
                        stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE)

logf = open(LOG, "w", encoding="utf-8")


def log(text):
    logf.write(text + "\n")
    logf.flush()


def stderr_reader():
    for line in proc.stderr:
        log("[stderr] " + line.decode("utf-8", "replace").rstrip())


threading.Thread(target=stderr_reader, daemon=True).start()

messages = queue.Queue()


def stdout_reader():
    while True:
        headers = {}
        while True:
            line = proc.stdout.readline()
            if not line:
                messages.put(None)
                return
            line = line.strip()
            if not line:
                break
            key, value = line.split(b":", 1)
            headers[key.strip().lower()] = value.strip()
        length = int(headers[b"content-length"])
        messages.put(json.loads(proc.stdout.read(length)))


threading.Thread(target=stdout_reader, daemon=True).start()


def send(msg):
    data = json.dumps(msg).encode()
    proc.stdin.write(b"Content-Length: %d\r\n\r\n" % len(data) + data)
    proc.stdin.flush()


def uri(path):
    return pathlib.Path(path).as_uri()


root_uri = uri(ROOT)
target_uri = uri(TARGET)

send({"jsonrpc": "2.0", "id": 1, "method": "initialize", "params": {
    "processId": os.getpid(),
    "clientInfo": {"name": "ib-headless-sonarlint"},
    "rootPath": ROOT,
    "rootUri": root_uri,
    "workspaceFolders": [{"uri": root_uri, "name": "ib"}],
    "capabilities": {
        "workspace": {"configuration": True, "workspaceFolders": True},
        "window": {"workDoneProgress": True},
        "textDocument": {"publishDiagnostics": {"relatedInformation": True}},
    },
    "initializationOptions": {
        "productKey": "vscode",
        "productName": "SonarLint VSCode",
        "productVersion": "5.7.0",
        "workspaceName": "ib",
        "showVerboseLogs": True,
        "platform": "windows",
        "architecture": "x64",
        "additionalAttributes": {"vscode": {"uiKind": 1}},
        "enableNotebooks": False,
        "connections": {"sonarqube": [], "sonarcloud": []},
        "rules": {},
        "focusOnNewCode": False,
    },
}})

diagnostics = {}
opened = False
deadline = time.time() + 900
diag_seen_at = None

while time.time() < deadline:
    try:
        msg = messages.get(timeout=0.5)
    except queue.Empty:
        msg = "none"
    if msg is None:
        log("[ls] stdout closed")
        break
    if msg == "none":
        if opened and diag_seen_at and time.time() - diag_seen_at > 10:
            break
        continue

    log("[ls] " + json.dumps(msg)[:2000])

    if "id" in msg and "method" not in msg:
        if msg["id"] == 1:
            send({"jsonrpc": "2.0", "method": "initialized", "params": {}})
            with open(TARGET, "r", encoding="utf-8") as f:
                text = f.read()
            send({"jsonrpc": "2.0", "method": "textDocument/didOpen", "params": {
                "textDocument": {"uri": target_uri, "languageId": "cpp", "version": 1, "text": text}}})
            opened = True
            log("[client] opened " + target_uri)
        continue

    method = msg.get("method")
    if "id" in msg:
        params = msg.get("params") or {}
        result = None
        if method == "workspace/configuration":
            result = []
            for item in params.get("items", []):
                if item.get("section") == "sonarlint":
                    result.append({"pathToCompileCommands": os.path.join(ROOT, "build", "logs", "compile_commands_sonar.json")})
                else:
                    result.append({})
        elif method == "workspace/workspaceFolders":
            result = [{"uri": root_uri, "name": "ib"}]
        elif method == "sonarlint/isOpenInEditor":
            result = True
        elif method == "sonarlint/listFilesInFolder":
            result = {"foundFiles": []}
        elif method == "sonarlint/hasJoinedIdeLabs":
            result = False
        elif method == "sonarlint/isIgnoredByScm":
            result = False
        elif method == "sonarlint/shouldAnalyseFile":
            result = True
        send({"jsonrpc": "2.0", "id": msg["id"], "result": result})
    elif method == "textDocument/publishDiagnostics":
        params = msg["params"]
        diagnostics[params["uri"]] = params.get("diagnostics", [])
        if params["uri"] == target_uri:
            diag_seen_at = time.time()

try:
    send({"jsonrpc": "2.0", "id": 2, "method": "shutdown", "params": None})
    send({"jsonrpc": "2.0", "method": "exit", "params": None})
except Exception:
    pass
time.sleep(1)
proc.kill()

diags = diagnostics.get(target_uri, [])
print(f"diagnostics for {TARGET}: {len(diags)}")
for d in diags:
    rule = (d.get("code") or "")
    line = d.get("range", {}).get("start", {}).get("line", -1) + 1
    print(f"  {line}: [{rule}] {d.get('message')}")


import sys, json, urllib.request, gzip, os, time
TOKEN = os.popen("C:/Users/routa/AppData/Local/hermes/tools/git-2.56.1+1-win32-x64/ucrt64/bin/git-credential-manager.exe").read() if False else None
# get token via credential manager with input
import subprocess
p = subprocess.Popen(["C:/Users/routa/AppData/Local/hermes/tools/git-2.56.1+1-win32-x64/ucrt64/bin/git-credential-manager.exe","get"],
    stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
out,_ = p.communicate("protocol=https\nhost=github.com\n\n")
creds = dict(l.split("=",1) for l in out.strip().splitlines() if "=" in l)
token = creds["password"]

class NRH(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, req, fp, code, msg, headers, newurl):
        nr = super().redirect_request(req, fp, code, msg, headers, newurl)
        if nr is not None and "Authorization" in nr.headers: del nr.headers["Authorization"]
        return nr
opener = urllib.request.build_opener(NRH())

def api(url):
    req = urllib.request.Request(url, headers={"Authorization":"Bearer "+token,"Accept":"application/vnd.github+json"})
    with opener.open(req) as r: return json.loads(r.read().decode())

def get_run(rid):
    return api(f"https://api.github.com/repos/routaters/X6739-GKI-6.18/actions/runs/{rid}")

def job_logs(rid, outdir):
    os.makedirs(outdir, exist_ok=True)
    runs = api(f"https://api.github.com/repos/routaters/X6739-GKI-6.18/actions/runs/{rid}/jobs?per_page=100")
    for j in runs["jobs"]:
        jid = j["id"]
        name = j["name"].replace(" ","_").replace("/","_")
        req = urllib.request.Request(f"https://api.github.com/repos/routaters/X6739-GKI-6.18/actions/jobs/{jid}/logs",
             headers={"Authorization":"Bearer "+token,"Accept-Encoding":"identity"})
        try:
            with opener.open(req) as r: raw = r.read()
            if raw[:2]==b"\x1f\x8b": text = gzip.decompress(raw).decode("utf-8","replace")
            else: text = raw.decode("utf-8","replace")
            with open(os.path.join(outdir, name.replace(" ","_")+".txt"),"w",encoding="utf-8",newline="\n") as f:
                f.write(text)
        except Exception as e:
            print("ERR", name, e)

if __name__ == "__main__":
    rid = int(sys.argv[1]); outdir = sys.argv[2]
    r = get_run(rid)
    print("run", rid, r["name"], r["conclusion"], r["status"])
    job_logs(rid, outdir)
    # print job conclusions
    runs = api(f"https://api.github.com/repos/routaters/X6739-GKI-6.18/actions/runs/{rid}/jobs?per_page=100")
    for j in runs["jobs"]:
        print(j["conclusion"], j["name"])

#!/usr/bin/env python3
# discord.py RESULTS PREVIOUS CONFIG=NAME...: post one message with every build's result to the Discord webhook
# in $DISCORD_WEBHOOK, with a line for each landmark a build reached since the previous results.
#
# RESULTS and PREVIOUS hold CONFIG.json files from status.py, and byte-exact-CONFIG.json from the byte-exact job
# (byte-exact.json for the "diablo" entry). A build without a previous result counts as starting from nothing, so
# a newly tracked build announces the landmarks it has already reached. A missing current result shows as
# failed. Without DISCORD_WEBHOOK it prints the message instead.
import json
import os
import subprocess
import sys
import urllib.request
from datetime import datetime, timezone

results, previous = sys.argv[1], sys.argv[2]
builds = [a.split("=", 1) for a in sys.argv[3:]]
NOTHING = {"functions": 0, "total": 1, "lines": None}


def load(d, name):
    try:
        return json.load(open(os.path.join(d, name + ".json")))
    except (OSError, ValueError):
        return None


def landmark(now, before):
    pct, was = 100 * now["functions"] / now["total"], 100 * before["functions"] / before["total"]
    if pct == 100 and was < 100:
        return "🎉 every function matches the original!"
    if pct < 100 and was == 100:
        return "💔 no longer every function matches."
    for m in (99, 95, 90, 75, 50):
        if pct >= m > was:
            return f"🏁 {m}% of functions match!"
    lines, had = now["lines"], before["lines"]
    for m in (10, 100, 500, 1000, 5000, 10000):
        if lines < m and (had is None or had >= m):
            return f"📉 under {m} differing lines!"
    return None


milestones, fields = [], []
for cfg, name in builds:
    now, before = load(results, cfg), load(previous, cfg) or NOTHING
    m = None
    if now is None:
        value = "❌ no result (the build or comparison failed)"
    else:
        value = f"{now['functions']}/{now['total']} functions ({100 * now['functions'] / now['total']:.1f}%)\n{now['lines']} differing lines"
        m = landmark(now, before)
    key = "byte-exact" if cfg == "diablo" else f"byte-exact-{cfg}"
    exact, was = load(results, key), load(previous, key)
    if exact is not None:
        value += "\n✅ byte-exact" if exact["byte_exact"] else f"\n❌ not byte-exact ({exact['md5']})"
        if exact["byte_exact"] and not (was and was["byte_exact"]):
            m = "🏆 byte-exact, the build is identical to the original!"
        elif not exact["byte_exact"] and was and was["byte_exact"]:
            m = "💔 no longer byte-exact."
    if m:
        milestones.append(f"**{name}**: {m}")
    fields.append({"name": name, "value": value, "inline": True})


def git(fmt):
    return subprocess.run(["git", "log", "-1", os.environ.get("GITHUB_SHA", "HEAD"), f"--pretty={fmt}"],
                          capture_output=True, text=True).stdout.strip()


author, committer = git("%aN"), git("%cN")
sha = os.environ.get("GITHUB_SHA", "")
server, repo = os.environ.get("GITHUB_SERVER_URL", ""), os.environ.get("GITHUB_REPOSITORY", "")
payload = {
    "content": "\n".join(milestones),
    "avatar_url": "https://github.githubassets.com/favicons/favicon.png",
    "embeds": [{
        "author": {
            "name": f"Build #{os.environ.get('GITHUB_RUN_NUMBER', '')}",
            "url": f"{server}/{repo}/actions/runs/{os.environ.get('GITHUB_RUN_ID', '')}",
            "icon_url": "https://github.githubassets.com/favicons/favicon.png",
        },
        "title": f"[`{sha[:7]}`] {git('%s')}",
        "url": f"{server}/{repo}/commit/{sha}",
        "description": f"{author} authored & committed" if author == committer else f"{author} authored & {committer} committed",
        "fields": fields,
        "timestamp": datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ"),
    }],
}

hook = os.environ.get("DISCORD_WEBHOOK")
if not hook:
    print(json.dumps(payload, indent=2, ensure_ascii=False))
    sys.exit()
req = urllib.request.Request(hook, json.dumps(payload).encode(), {"Content-Type": "application/json", "User-Agent": "GitHubActions-Webhook"})
try:
    urllib.request.urlopen(req)
    print("[Webhook]: Successfully sent the webhook.")
except Exception as e:
    print(f"[Webhook]: Unable to send webhook: {e}")

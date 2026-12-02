#!/bin/bash

# based on https://github.com/k3rn31p4nic/travis-ci-discord-webhook

# Only run for commits/builds on master, not for PRs for now
if [[ "$GITHUB_EVENT_NAME" != "push" || "$GITHUB_REF_NAME" != "master" ]]; then
  exit
fi

# Webhook URL missing, do nothing
if [ -z "$2" ]; then
  exit
fi

# Landmarks: compare with the previous result ($4, empty if unknown)
lines() { # changed lines in "N% change, I insertions(+), D deletions(-)"
  [[ "$1" =~ ([0-9]+)\ insertions.*\ ([0-9]+)\ deletions ]] && echo $((BASH_REMATCH[1] + BASH_REMATCH[2]))
}
percent() {
  [[ "$1" =~ ^([0-9]+)%\ change ]] && echo "${BASH_REMATCH[1]}"
}
MILESTONE=""
if [ -n "$4" ]; then
  if [ "$1" == "byte-exact" ] && [ "$4" != "byte-exact" ]; then
    MILESTONE="🏆 Byte-exact: the build is identical to the original!"
  elif [ "$1" != "byte-exact" ] && [ "$4" == "byte-exact" ]; then
    MILESTONE="💔 No longer byte-exact."
  else
    now=$(lines "$1"); before=$(lines "$4")
    if [ -n "$now" ] && [ -n "$before" ]; then
      if [ "$now" -eq 0 ] && [ "$before" -gt 0 ]; then
        MILESTONE="🎉 Every instruction matches the original!"
      elif [ "$now" -gt 0 ] && [ "$before" -eq 0 ]; then
        MILESTONE="💔 No longer an instruction match."
      else
        for m in 10 50 100 250 500 1000 2500 5000; do
          if [ "$before" -ge "$m" ] && [ "$now" -lt "$m" ]; then
            MILESTONE="🏁 Under $m differing lines!"
            break
          fi
        done
        if [ -z "$MILESTONE" ] && [ "$(percent "$1")" -lt "$(percent "$4")" ]; then
          MILESTONE="📉 Down to $(percent "$1")% change!"
        fi
      fi
    fi
  fi
fi

# MILESTONES_ONLY=1: only report landmarks
if [ -n "$MILESTONES_ONLY" ] && [ -z "$MILESTONE" ]; then
  exit
fi

echo -e "[Webhook]: Sending webhook to Discord...\\n";

AUTHOR_NAME="$(git log -1 "$GITHUB_SHA" --pretty="%aN")"
COMMITTER_NAME="$(git log -1 "$GITHUB_SHA" --pretty="%cN")"
COMMIT_SUBJECT="$(git log -1 "$GITHUB_SHA" --pretty="%s")"
COMMIT_MESSAGE="$(git log -1 "$GITHUB_SHA" --pretty="%b")"

if [ "$AUTHOR_NAME" == "$COMMITTER_NAME" ]; then
  CREDITS="$AUTHOR_NAME authored & committed"
else
  CREDITS="$AUTHOR_NAME authored & $COMMITTER_NAME committed"
fi

TIMESTAMP=$(date --utc +%FT%TZ)
WEBHOOK_DATA='{
  "content": "'"$MILESTONE"'",
  "avatar_url": "https://github.githubassets.com/favicons/favicon.png",
  "embeds": [ {
    "author": {
      "name": "'"$3"' (Build #'"$GITHUB_RUN_NUMBER"')",
      "url": "'"$GITHUB_SERVER_URL/$GITHUB_REPOSITORY/actions/runs/$GITHUB_RUN_ID"'",
      "icon_url": "https://github.githubassets.com/favicons/favicon.png"
    },
    "title": "['"\`${GITHUB_SHA:0:7}\`"'] '"$COMMIT_SUBJECT"'",
    "url": "'"$GITHUB_SERVER_URL/$GITHUB_REPOSITORY/commit/$GITHUB_SHA"'",
    "description": "'"$CREDITS"'",
    "fields": [
      {
        "name": "Binary accuracy",
        "value": "'"$1"'",
        "inline": true
      }
    ],
    "timestamp": "'"$TIMESTAMP"'"
  } ]
}'

(curl --fail --progress-bar -A "GitHubActions-Webhook" -H Content-Type:application/json -H X-Author:diasurgical -d "$WEBHOOK_DATA" "$2" \
  && echo -e "\\n[Webhook]: Successfully sent the webhook.") || echo -e "\\n[Webhook]: Unable to send webhook."

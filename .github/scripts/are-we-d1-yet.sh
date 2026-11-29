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

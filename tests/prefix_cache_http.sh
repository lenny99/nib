#!/bin/sh
# Run against an already running Nib server.
set -eu

base_url=${NIB_URL:-http://127.0.0.1:4444}
base_url=${base_url%/}
timeout=${NIB_TIMEOUT:-180}

prefix=
i=0
while [ "$i" -lt 200 ]; do
    prefix="$prefix This shared prefix keeps the token sequence stable for the cache test."
    i=$((i + 1))
done

post() {
    last_message=$1
    cat <<EOF | curl --fail --silent --show-error --max-time "$timeout" \
        -H 'Content-Type: application/json' --data-binary @- \
        "$base_url/v1/chat/completions"
{"model":"inkling-2-mini","messages":[{"role":"system","content":"$prefix"},{"role":"user","content":"$last_message"}],"temperature":0,"max_tokens":1,"stream":false}
EOF
}

post 'Request A. Reply with OK.' >/dev/null
response_b=$(post 'Request B. Reply with OK.')

hits=$(printf '%s\n' "$response_b" |
    sed -n 's/.*"prompt_cache_hit_tokens"[[:space:]]*:[[:space:]]*\([0-9][0-9]*\).*/\1/p')

if [ -z "$hits" ]; then
    echo 'FAIL: response B has no usage.prompt_cache_hit_tokens' >&2
    echo "$response_b" >&2
    exit 1
fi

if [ "$hits" -le 0 ]; then
    echo "FAIL: response B reused $hits prompt tokens" >&2
    echo "$response_b" >&2
    exit 1
fi

printf 'PASS: response B reused %s prompt tokens.\n' "$hits"

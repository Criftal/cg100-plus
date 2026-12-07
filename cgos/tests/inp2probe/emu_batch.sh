#!/bin/bash
# usage: emu_batch.sh callsfile   (each line: emu keys for one ./emu call)
exec 9>/tmp/cg100-emu.lock
flock -w 60 9 || { echo "emu lock busy"; exit 1; }
if ! curl -s -m 2 localhost:9335/json/version >/dev/null; then
  brave-origin --headless=new --remote-debugging-port=9335 --user-data-dir=$HOME/.config/brave-cg100emu --window-size=530,900 --no-first-run about:blank 9>&- >/dev/null 2>&1 &
  for i in $(seq 40); do curl -s -m 1 localhost:9335/json/version >/dev/null && break; sleep 0.5; done
  cd ~/dev/cg100-plus/emu && CDP_PORT=9335 node open_embed.js >/dev/null 2>&1 && CDP_PORT=9335 node trpage.js click 17 289 >/dev/null 2>&1; sleep 8
  STARTED=1
fi
cd ~/dev/cg100-plus/emu
while IFS= read -r line; do
  [ -z "$line" ] && continue
  echo "== $line" | cut -c1-80
  CDP_PORT=9335 timeout 300 ./emu $line 2>&1 | tail -2
done < "$1"
CDP_PORT=9335 timeout 20 ./emu AC HOME >/dev/null 2>&1
[ -n "$KEEP" ] || pkill -f "user-data-dir=$HOME/.config/brave-cg100emu"
echo done

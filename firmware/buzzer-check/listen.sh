#!/bin/bash
# Record the Mac's default mic while the board beeps, then judge the 4 kHz tone.
# usage: listen.sh /dev/cu.usbmodemXXXX   (mic: ffmpeg avfoundation device 0)
# Needs microphone permission for the app running it. Put the mic near the buzzer.
PORT=${1:?port}; D=$(mktemp -d)
ffmpeg -hide_banner -loglevel error -f avfoundation -i ":0" -t 16 -ac 1 -ar 16000 "$D/r.wav" </dev/null 2>"$D/err" &
sleep 2
~/.platformio/penv/bin/python - "$PORT" "$D" <<'P'
import sys,time,subprocess,wave,struct,math
port,d=sys.argv[1:3]
import os
# reset board by toggling RTS via stty-less open: use pio's pyserial if present
try:
    import serial
    s=serial.Serial(port,115200); s.dtr=False; s.rts=True; time.sleep(.1); s.rts=False
except Exception as e:
    print("note: could not reset board:",e)
time.sleep(15)
P
wait
if [ -s "$D/err" ]; then echo "FAIL: cannot record: $(cat $D/err)"; exit 2; fi
ffmpeg -y -hide_banner -loglevel error -i "$D/r.wav" -af "highpass=f=3000,lowpass=f=5000" "$D/hp.wav" </dev/null
python3 -I - "$D/hp.wav" <<'P'
import sys,wave,struct,math
w=wave.open(sys.argv[1]); sr=w.getframerate()
raw=w.readframes(10**9); n=len(raw)//2; d=struct.unpack('<%dh'%n,raw[:n*2])
W=sr//20; r=[math.sqrt(sum(x*x for x in d[i:i+W])/W) for i in range(0,n-W,W)]
med=max(sorted(r)[len(r)//2],1)
db=[20*math.log10(max(x,1)/med) for x in r]
# beep groups: runs of loud windows separated by >0.6 s
on=[i for i,x in enumerate(db) if x>=15]
groups=[]
for i in on:
    if groups and i-groups[-1][-1] <= 12: groups[-1].append(i)
    else: groups.append([i])
print(f"noise median {med:.0f}; beep groups found: {len(groups)} (expect 2: A then B)")
for k,g in enumerate(groups):
    print(f"  group {k+1}: t={g[0]/20:.1f}s, {max(db[i] for i in g):.0f} dB peak")
if groups: print("PASS: buzzer audible (>=15 dB over noise)")
else: print("FAIL: no tone heard. Mic too far, or buzzer silent")
P

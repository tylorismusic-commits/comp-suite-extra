#!/usr/bin/env python3
"""Comp Suite EXTRA reference tuning harness.

Renders a reference VST3 through REAPER (headless, Lua driven) and our own
model through build/comp_offline_render on identical signals, then reports the
numbers the models are tuned against: static compression curve, attack and
release timing, and harmonic content.

SPDX-License-Identifier: GPL-3.0-or-later
"""
import math
import os
import struct
import subprocess
import sys
import tempfile
import wave

SR = 48000
BASE = "/tmp/opencode/ref"
os.makedirs(BASE, exist_ok=True)


# ---------------------------------------------------------------------------
# WAV helpers
# ---------------------------------------------------------------------------
def write_wav(path, left, right=None, sr=SR, bits=24):
    right = right if right is not None else left
    with wave.open(path, "wb") as w:
        w.setnchannels(2)
        w.setsampwidth(bits // 8)
        w.setframerate(sr)
        frames = bytearray()
        if bits == 24:
            for a, b in zip(left, right):
                for v in (a, b):
                    iv = int(max(-1.0, min(1.0, v)) * 8388607)
                    frames += struct.pack("<i", iv)[0:3]
        elif bits == 32:
            for a, b in zip(left, right):
                for v in (a, b):
                    iv = int(max(-1.0, min(1.0, v)) * 2147483647)
                    frames += struct.pack("<i", iv)
        else:
            for a, b in zip(left, right):
                for v in (a, b):
                    iv = int(max(-1.0, min(1.0, v)) * 32767)
                    frames += struct.pack("<h", iv)
        w.writeframes(bytes(frames))


def read_wav(path):
    with wave.open(path, "rb") as w:
        n = w.getnframes()
        ch = w.getnchannels()
        sw = w.getsampwidth()
        raw = w.readframes(n)
    out = [[], []]
    if sw == 2:
        for i in range(n):
            for c in range(min(ch, 2)):
                v = struct.unpack("<h", raw[(i * ch + c) * 2:(i * ch + c) * 2 + 2])[0]
                out[c].append(v / 32768.0)
    elif sw == 3:
        for i in range(n):
            for c in range(min(ch, 2)):
                b = raw[(i * ch + c) * 3:(i * ch + c) * 3 + 3]
                v = int.from_bytes(b, "little", signed=False)
                if v & 0x800000:
                    v -= 1 << 24
                out[c].append(v / 8388608.0)
    else:
        for i in range(n):
            for c in range(min(ch, 2)):
                v = struct.unpack(
                    "<i", raw[(i * ch + c) * 4:(i * ch + c) * 4 + 4])[0]
                out[c].append(v / 2147483648.0)
    return out[0], out[1]


def write_raw(path, left, right):
    with open(path, "wb") as f:
        for a, b in zip(left, right):
            f.write(struct.pack("<ff", a, b))


def read_raw(path):
    raw = open(path, "rb").read()
    n = len(raw) // 8
    vals = struct.unpack("<%df" % (2 * n), raw[:n * 8])
    return list(vals[0::2]), list(vals[1::2])


def db_to_amp(db):
    return 10.0 ** (db / 20.0)


def amp_to_db(a):
    return 20.0 * math.log10(max(a, 1e-12))


def rms(x, a, b):
    s = 0.0
    for i in range(a, b):
        s += x[i] * x[i]
    return math.sqrt(s / max(1, b - a))


# ---------------------------------------------------------------------------
# REAPER Lua renderer
# ---------------------------------------------------------------------------
LUA_TEMPLATE = r'''
reaper.Main_OnCommand(40859, 0)
reaper.PreventUIRefresh(1)
reaper.InsertTrackAtIndex(0, true)
local track = reaper.GetTrack(0, 0)
local fx = reaper.TrackFX_AddByName(track, "%(plugin)s", false, -1)
if fx < 0 then
  local f = io.open("%(err)s", "w")
  f:write("add failed")
  f:close()
  reaper.Main_OnCommand(40004, 0)
  return
end
%(setparams)s
local item = reaper.AddMediaItemToTrack(track)
reaper.SetMediaItemInfo_Value(item, "D_POSITION", 0.0)
reaper.SetMediaItemInfo_Value(item, "D_LENGTH", %(length).6f)
local take = reaper.AddTakeToMediaItem(item)
local src = reaper.PCM_Source_CreateFromFile("%(inwav)s")
reaper.SetMediaItemTake_Source(take, src)
reaper.GetSetProjectInfo(0, "RENDER_BOUNDSFLAG", 0, true)
reaper.GetSetProjectInfo(0, "RENDER_STARTPOS", 0.0, true)
reaper.GetSetProjectInfo(0, "RENDER_ENDPOS", %(length).6f, true)
reaper.GetSetProjectInfo(0, "RENDER_SRATE", 48000, true)
reaper.GetSetProjectInfo(0, "RENDER_CHANNELS", 2, true)
reaper.GetSetProjectInfo_String(0, "RENDER_FILE", "%(outdir)s", true)
reaper.GetSetProjectInfo_String(0, "RENDER_PATTERN", "%(pattern)s", true)
reaper.GetSetProjectInfo_String(0, "RENDER_FORMAT", "evaw", true)
reaper.GetSetProjectInfo(0, "RENDER_TAILFLAG", 0, true)
reaper.GetSetProjectInfo(0, "RENDER_ADDTOPROJ", 0, true)
reaper.Main_SaveProjectEx(0, "%(saveas)s", 0)
reaper.Main_OnCommand(41824, 0)
local done = io.open("%(done)s", "w")
done:write("ok")
done:close()
reaper.Main_OnCommand(40004, 0)
'''


def render_reaper(plugin, params, in_wav, out_wav):
    """Render `in_wav` through a VST3 (params: {param_index: normalized})."""
    import signal
    import time
    outdir = os.path.dirname(out_wav)
    pattern = os.path.basename(out_wav)[:-4]
    if os.path.exists(out_wav):
        os.remove(out_wav)
    left, _ = read_wav(in_wav)
    length = len(left) / SR
    setparams = "\n".join(
        "reaper.TrackFX_SetParamNormalized(track, fx, %d, %.8f)" % (k, v)
        for k, v in sorted(params.items()))
    err = os.path.join(BASE, "lua_err.txt")
    done = os.path.join(BASE, "render_done.txt")
    for f in (err, done):
        if os.path.exists(f):
            os.remove(f)
    lua = LUA_TEMPLATE % dict(plugin=plugin, setparams=setparams,
                              length=length, inwav=in_wav, outdir=outdir,
                              pattern=pattern, err=err,
                              saveas=os.path.join(BASE, "auto_render.rpp"),
                              done=done)
    lua_path = os.path.join(BASE, "render.lua")
    with open(lua_path, "w") as f:
        f.write(lua)
    log = open(os.path.join(BASE, "reaper.log"), "w")
    proc = subprocess.Popen(
        ["xvfb-run", "-a", "reaper", "-nosplash", "-newinst", lua_path],
        stdout=log, stderr=subprocess.STDOUT, start_new_session=True)
    deadline = time.time() + 90
    ok = False
    while time.time() < deadline:
        if os.path.exists(done):
            ok = True
            break
        if proc.poll() is not None:
            break
        time.sleep(0.05)
    time.sleep(0.25)
    try:
        os.killpg(os.getpgid(proc.pid), signal.SIGKILL)
    except Exception:
        pass
    try:
        proc.wait(timeout=5)
    except Exception:
        pass
    log.close()
    if not ok or not os.path.exists(out_wav):
        print(open(os.path.join(BASE, "reaper.log")).read()[-1500:])
        raise RuntimeError("reference render failed: " + out_wav)
    return read_wav(out_wav)


def render_ours(model, controls, in_wav):
    """Render `in_wav` through our engine (build/comp_offline_render)."""
    left, right = read_wav(in_wav)
    raw_in = os.path.join(BASE, "ours_in.f32")
    raw_out = os.path.join(BASE, "ours_out.f32")
    write_raw(raw_in, left, right)
    args = ["%d" % SR, "model=%d" % model]
    for k, v in controls.items():
        args.append("%s=%s" % (k, v))
    exe = os.path.join(os.path.dirname(os.path.dirname(
        os.path.abspath(__file__))), "build", "comp_offline_render")
    subprocess.run([exe, raw_in, raw_out] + args, check=True,
                   capture_output=True)
    return read_raw(raw_out)


# ---------------------------------------------------------------------------
# Signals
# ---------------------------------------------------------------------------
def make_staircase(levels, step_s=0.7, hz=1000.0, lead_s=0.3):
    """Tone staircase.  Returns (left, right) and the level window table."""
    out = []
    nlead = int(lead_s * SR)
    for i in range(nlead):
        out.append(0.0)
    for db in levels:
        a = db_to_amp(db)
        n = int(step_s * SR)
        for i in range(n):
            out.append(a * math.sin(2 * math.pi * hz * i / SR))
    return out, out


def make_step(low_db, high_db, low1=1.0, high=1.0, low2=1.5, hz=1000.0):
    out = []
    for db, dur in ((low_db, low1), (high_db, high), (low_db, low2)):
        a = db_to_amp(db)
        n = int(dur * SR)
        for i in range(n):
            out.append(a * math.sin(2 * math.pi * hz * i / SR))
    return out, out


def make_tone(hz, db, dur):
    a = db_to_amp(db)
    n = int(dur * SR)
    x = [a * math.sin(2 * math.pi * hz * i / SR) for i in range(n)]
    return x, list(x)


# ---------------------------------------------------------------------------
# Analysis
# ---------------------------------------------------------------------------
def staircase_gain(inp, outp, levels, step_s=0.7, lead_s=0.3):
    """Returns [(in_db, out_db, gain_db)] measured over the tail of each step."""
    res = []
    n = int(step_s * SR)
    lead = int(lead_s * SR)
    for k, db in enumerate(levels):
        a = lead + k * n + int(0.55 * n)
        b = lead + (k + 1) * n - int(0.05 * n)
        ri = rms(inp[0], a, b)
        ro = rms(outp[0], a, b)
        res.append((amp_to_db(ri), amp_to_db(ro), amp_to_db(ro) - amp_to_db(ri)))
    return res


def tone_harmonics(x, start_s, dur_s, f0, count=6):
    """Relative dB of harmonics 1..count (0 dB = fundamental)."""
    a = int(start_s * SR)
    n = int(dur_s * SR)
    seg = x[a:a + n]
    amps = []
    for h in range(1, count + 1):
        f = f0 * h
        w = 2 * math.pi * f / SR
        c = 2 * math.cos(w)
        s1 = s2 = 0.0
        for v in seg:
            s0 = v + c * s1 - s2
            s2, s1 = s1, s0
        power = s1 * s1 + s2 * s2 - c * s1 * s2
        amps.append(math.sqrt(max(power, 0.0)) / n)
    fund = max(amps[0], 1e-12)
    return [amp_to_db(a / fund) for a in amps]


def envelope_db(x, block=96):
    """Smoothed |x| envelope in dB, block-averaged RMS."""
    out = []
    for i in range(0, len(x) - block, block):
        out.append(amp_to_db(rms(x, i, i + block)))
    return out


def step_times(inp, outp, low1=1.0, high=1.0, low2=1.5, window=0.010):
    """Attack and release times from a low/high/low step signal.

    Uses 10 ms RMS windows.  Attack is the time from the start of the high
    step until GR reaches 63% of its final value; release is the time after
    the high step ends until GR falls to 37% of its final value.
    """
    xi = inp[0]
    xo = outp[0]
    n1 = int(low1 * SR)
    nh = int(high * SR)
    n2 = n1 + nh
    w = int(window * SR)

    def gr_at(a):
        b = min(len(xo), a + w)
        if b <= a:
            return 0.0
        return amp_to_db(rms(xi, a, b)) - amp_to_db(rms(xo, a, b))

    final_gr = gr_at(n2 - int(0.08 * SR))
    t = 0.0
    attack = None
    while t < high - 0.05:
        if gr_at(n1 + int(t * SR)) >= 0.63 * final_gr:
            attack = t
            break
        t += 0.001
    t = 0.0
    release = None
    while t < low2 - 0.03:
        if gr_at(n2 + int(t * SR)) <= 0.37 * final_gr:
            release = t
            break
        t += 0.001
    return attack, release, final_gr


def rel_step_times(inp, outp, low1=1.0, high=1.0, low2=4.0, window=0.010):
    """Attack/release times measured relative to the unit's own quiet gain."""
    xi, xo = inp[0], outp[0]
    n1 = int(low1 * SR)
    nh = int(high * SR)
    n2 = n1 + nh
    w = int(window * SR)

    def gain_db(a):
        b = min(len(xo), a + w)
        return amp_to_db(rms(xo, a, b)) - amp_to_db(rms(xi, a, b))

    quiet = gain_db(n2 + int(max(0.0, low2 - 0.2) * SR))
    high_gain = gain_db(n2 - int(0.08 * SR))
    final_gr = quiet - high_gain
    t = 0.0
    attack = None
    while t < high - 0.05:
        if quiet - gain_db(n1 + int(t * SR)) >= 0.63 * final_gr:
            attack = t
            break
        t += 0.001
    t = 0.0
    release = None
    while t < low2 - 0.03:
        if quiet - gain_db(n2 + int(t * SR)) <= 0.37 * final_gr:
            release = t
            break
        t += 0.001
    return attack, release, final_gr


def fmt_staircase(rows):
    return "  ".join("%+.0f:%+.1f" % (i, o) for i, o, g in rows)

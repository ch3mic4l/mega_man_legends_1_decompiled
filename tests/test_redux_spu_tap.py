"""Execute the patched Redux writer/mixer on known frames without Redux or game data.

The existing DSP is deliberately absent: the harness supplies voice/reverb sums and
CD frames, then tests the actual added scheduling, final mix and WAV functions.
"""
import os
from pathlib import Path
import shutil
import struct
import subprocess
import wave

import pytest

ROOT = Path(__file__).resolve().parents[1]

STUB = r'''
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <deque>
#include <iterator>
#include <string>
namespace PCSX {
struct CPU { struct {uint64_t cycle = 0;} m_regs; };
struct Emulator {CPU *m_cpu; uint64_t m_psxClockSpeed = 33868800;} ;
Emulator *g_emulator;
namespace SPU {
struct SDLAudio {struct Frame {int16_t L = 0, R = 0;};};
struct impl {
 static bool captureMode() {return std::getenv("MML_REDUX_SPU_WAV");}
 static constexpr unsigned NSSIZE = 45;
 struct ControlFlags {static constexpr unsigned CDAudioEnable = 1, CDReverbEnable = 4;};
 struct {void init(unsigned){}} m_reverb;
 unsigned spuCtrl = 1;
 int m_captureMix[2] = {}, SSumL[45] = {}, SSumR[45] = {}, fmodInput[45] = {};
 uint16_t regArea[256] = {};
 uint16_t spuMem[0x40000] = {};
 uint8_t spuBuffer[1024] = {};
 int16_t *pS = nullptr;
 int iCycle = 0, gauss_ptr = 0, gauss_window[8] = {};
 FILE *m_capture = nullptr, *m_captureParts = nullptr, *m_captureVoices = nullptr;
 FILE *m_captureWet = nullptr, *m_captureHistory = nullptr;
 int32_t m_captureVoice[24][4] = {};
 int m_captureDry[2] = {};
 uint64_t m_captureCycle = 0;
 uint32_t m_captureFrames = 0;
 uint64_t m_captureCDFrames = 0, m_captureCDUsed = 0, m_captureCDMaxDepth = 0;
 bool m_captureRendering = false, m_captureRestoring = false, spuIsOpen = true;
 std::deque<SDLAudio::Frame> m_captureCD;
 void beginCapture(); void finishCapture(); bool syncCapture();
 void captureFrame(); void captureKey(uint32_t, uint16_t); void captureCD(const SDLAudio::Frame *, size_t);
 void captureWet();
 void MainThread(){if(m_captureWet)captureWet();captureFrame();}
};}}
using PCSX::g_emulator;
'''

DRIVER = r'''
int main(int argc, char **argv) {
    PCSX::CPU cpu;
    PCSX::Emulator emu{&cpu};
    PCSX::g_emulator = &emu;
    PCSX::SPU::impl spu;
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "boot") {
        spu.spuIsOpen = false;
        spu.syncCapture();
        if (spu.m_capture) return 3;
        spu.spuIsOpen = true;
        cpu.m_regs.cycle = 100;
        spu.syncCapture();
        cpu.m_regs.cycle += 768;
        spu.syncCapture();
        spu.finishCapture();
        return 0;
    }
    spu.regArea[0xc0] = spu.regArea[0xc1] = 0x2000; // half main gain
    spu.regArea[0xd8] = spu.regArea[0xd9] = 0x4000; // half CD gain
    spu.regArea[0xcc] = 0x1234; spu.regArea[0xcd] = 0x56;
    spu.spuMem[0x7e0c0/2] = 0xfedc;
    spu.beginCapture();
    spu.m_captureVoice[23][0] = 32767;
    spu.m_captureVoice[23][1] = -12345;
    spu.m_captureVoice[23][2] = 678;
    spu.m_captureVoice[23][3] = -90;
    spu.captureKey(0xd8e, 0x180); // voice 23 off only when voice capture is enabled
    cpu.m_regs.cycle = 767;
    spu.syncCapture(); // no sample due
    cpu.m_regs.cycle = 768;
    spu.syncCapture(); // silence
    spu.m_captureMix[0] = 10000; spu.m_captureMix[1] = -10000;
    spu.m_captureDry[0] = 6000; spu.m_captureDry[1] = -7000;
    spu.regArea[23*8+3] = 123; spu.regArea[23*8+2] = 4096;
    spu.captureKey(0xd8a, 0x180); // voice 23 only; bit 8 is outside the SPU
    PCSX::SPU::SDLAudio::Frame cd{2000, -4000};
    spu.captureCD(&cd, 1);
    cpu.m_regs.cycle += 768;
    spu.syncCapture(); // (voice + scaled CD) * main
    spu.m_captureMix[0] = 60000; spu.m_captureMix[1] = -60000;
    cpu.m_regs.cycle += 768;
    spu.syncCapture(); // saturate before half main gain
    spu.m_captureMix[0] = 1; spu.m_captureMix[1] = -1;
    cpu.m_regs.cycle += 768;
    spu.syncCapture(); // signed floor rounding
    if (argc > 1 && std::string(argv[1]) == "sweep") spu.regArea[0xc0] = 0x8000;
    if (mode == "cdreverb" || mode == "cdreverb-silent") spu.spuCtrl |= 4;
    if (mode == "cdreverb") spu.captureCD(&cd, 1);
    if (argc > 1 && std::string(argv[1]) == "negative") {
        spu.regArea[0xc0] = spu.regArea[0xc1] = 0x6000; // negative half main
        spu.regArea[0xd8] = spu.regArea[0xd9] = 0xc000; // negative half CD
        spu.m_captureMix[0] = 10; spu.m_captureMix[1] = -10;
        cd = {5, -5}; spu.captureCD(&cd, 1);
    }
    if (argc > 1 && std::string(argv[1]) == "cd-off") {
        spu.spuCtrl = 0;
        cd = {1000, 1000}; spu.captureCD(&cd, 1);
    }
    if (argc > 1) {cpu.m_regs.cycle += 768; spu.syncCapture();}
    spu.finishCapture();
}
'''


@pytest.fixture(scope="module")
def harness(tmp_path_factory):
    compiler = shutil.which("c++")
    if not compiler:
        pytest.skip("host C++ compiler unavailable")
    patch = (ROOT / "tools/redux-patches/0004-spu-cycle-wav.patch").read_text()
    marker = "+// Opt-in reference capture:"
    added = patch[patch.index(marker):].split("diff --git", 1)[0].splitlines()
    assert all(line.startswith("+") for line in added)
    implementation = "\n".join(line[1:] for line in added)
    folder = tmp_path_factory.mktemp("tap-cpp")
    source = folder / "src/spu/spu.cc"
    source.parent.mkdir(parents=True)
    source.write_text(STUB + implementation + DRIVER)
    subprocess.run(["git", "apply", str(ROOT / "tools/redux-patches/0006-spu-live-wav.patch")],
                   cwd=folder, check=True, capture_output=True, text=True)
    binary = folder / "tap"
    subprocess.run([compiler, "-std=c++17", "-Wall", "-Werror", str(source), "-o", str(binary)],
                   check=True, capture_output=True, text=True)
    return binary


def test_known_mix_gain_saturation_clock_and_header(harness, tmp_path):
    path = tmp_path / "tap.wav"
    result = subprocess.run([harness], env=dict(os.environ, MML_REDUX_SPU_WAV=str(path)),
                            capture_output=True, text=True)
    assert result.returncode == 0, result.stderr
    with wave.open(str(path), "rb") as wav:
        assert wav.getparams()[:4] == (2, 2, 44100, 4)
        assert struct.unpack("<8h", wav.readframes(4)) == (0, 0, 5500, -6000, 16383, -16384, 0, -1)
    assert path.stat().st_size == 60
    assert "complete frames=4 rate=44100 cycle=3072 cd_frames=1 cd_used=1 cd_max_depth=1" in result.stderr


def test_boot_tap_is_opt_in_and_starts_on_the_open_spu_clock(harness, tmp_path):
    path = tmp_path / "boot.wav"
    env = dict(os.environ, MML_REDUX_SPU_WAV=str(path))
    env.pop("MML_REDUX_SPU_LIVE", None)
    result = subprocess.run([harness, "boot"], env=env, capture_output=True, text=True)
    assert result.returncode == 0 and not path.exists()
    result = subprocess.run([harness, "boot"], env=dict(env, MML_REDUX_SPU_LIVE="1"), capture_output=True, text=True)
    assert result.returncode == 0, result.stderr
    assert "begin cycle=100 rate=44100" in result.stderr
    assert "complete frames=1 rate=44100 cycle=868" in result.stderr
    with wave.open(str(path)) as wav:
        assert wav.getnframes() == 1 and wav.readframes(1) == bytes(4)


def test_voice_records_and_key_off_are_opt_in(harness, tmp_path):
    voices = tmp_path / 'voices'
    result = subprocess.run([harness], env=dict(os.environ, MML_REDUX_SPU_WAV=str(tmp_path/'out.wav'),
                            MML_REDUX_SPU_VOICES=str(voices)), capture_output=True, text=True)
    assert result.returncode == 0, result.stderr
    values = struct.unpack('<384i', voices.read_bytes())
    assert values[92:96] == (32767, -12345, 678, -90)
    assert values[:92] == (0,)*92
    assert result.stderr.count('spu-off:') == 1
    assert 'spu-off: sample=0 voice=23' in result.stderr


def test_wet_registers_and_before_sample_work_ram_are_observation_only(harness,tmp_path):
    path,wet = tmp_path/'out.wav',tmp_path/'wet'
    env = dict(os.environ,MML_REDUX_SPU_WAV=str(path),MML_REDUX_SPU_WET=str(wet))
    result = subprocess.run([harness],env=env,capture_output=True,text=True)
    assert result.returncode == 0,result.stderr
    assert struct.unpack('<24I',wet.read_bytes()) == (0x1234,0x56,0,0,0,0)*4
    history=Path(str(wet)+'.state').read_bytes()
    assert len(history)==8004
    assert struct.unpack_from('<IH',history)==(0,0xfedc)
    assert history[6:]==bytes(7998)
    before=path.read_bytes()
    env.pop('MML_REDUX_SPU_WET')
    result=subprocess.run([harness],env=env,capture_output=True,text=True)
    assert result.returncode==0 and path.read_bytes()==before


@pytest.mark.parametrize("mode,reason", [("sweep", "main-volume sweep"), ("cdreverb", "CD reverb")])
def test_unsupported_paths_fail_instead_of_silent_reference(harness, tmp_path, mode, reason):
    result = subprocess.run([harness, mode], env=dict(os.environ, MML_REDUX_SPU_WAV=str(tmp_path / "tap.wav")),
                            capture_output=True, text=True)
    assert result.returncode == 2 and f"spu-wav: FAIL {reason}" in result.stderr
    assert "spu-wav: complete" not in result.stderr


@pytest.mark.parametrize("mode,expected", [("negative", (-4, 4)), ("cd-off", (0, -1)), ("cdreverb-silent", (0, -1))])
def test_signed_gains_and_cd_enable(harness, tmp_path, mode, expected):
    path = tmp_path / "tap.wav"
    result = subprocess.run([harness, mode], env=dict(os.environ, MML_REDUX_SPU_WAV=str(path)),
                            capture_output=True, text=True)
    assert result.returncode == 0, result.stderr
    with wave.open(str(path), "rb") as wav:
        wav.setpos(4)
        assert struct.unpack("<2h", wav.readframes(1)) == expected


def test_components_and_key_indices_are_opt_in_and_reconstruct_mix(harness, tmp_path):
    wav_path, parts = tmp_path / "tap.wav", tmp_path / "tap.parts"
    result = subprocess.run([harness], env=dict(os.environ, MML_REDUX_SPU_WAV=str(wav_path),
                            MML_REDUX_SPU_PARTS=str(parts)), capture_output=True, text=True)
    assert result.returncode == 0, result.stderr
    values = struct.unpack("<32i", parts.read_bytes())
    assert values[8:16] == (6000, 4000, 1000, 16384, -7000, -3000, -2000, 16384)
    output = []
    for i in range(0, len(values), 4):
        dry, wet, cd, gain = values[i:i+4]
        output.append(max(-32768, min(32767, max(-32768, min(32767, dry+wet+cd))*gain//32768)))
    with wave.open(str(wav_path)) as wav:
        assert struct.unpack("<8h", wav.readframes(4)) == tuple(output)
    assert "spu-key: sample=1 voice=23 start=984 pitch=4096" in result.stderr
    assert result.stderr.count("spu-key:") == 1
    ordinary = subprocess.run([harness], env={k: v for k, v in dict(os.environ,
                              MML_REDUX_SPU_WAV=str(wav_path)).items() if k != "MML_REDUX_SPU_PARTS"},
                             capture_output=True, text=True)
    assert ordinary.returncode == 0 and "spu-key:" not in ordinary.stderr

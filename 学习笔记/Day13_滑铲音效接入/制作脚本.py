"""用用户的踩土录音制作滑铲候选音效；原文件不改，游戏暂不接入。"""
from pathlib import Path
import json
import subprocess
import wave
import numpy as np

ROOT = Path(r'C:\Users\yang9\source\repos\MyFirstGame')
SOURCE = Path(r'C:\Users\yang9\Desktop\游戏学习知识点\素材列表和一部分素材\角色冲刺声音改造素材（未完成）.mp3')
FFMPEG = ROOT / 'tmp/video-tools/imageio_ffmpeg/binaries/ffmpeg-win-x86_64-v9.0.2.exe'
OUT = ROOT / 'outputs/slide-sound'
OUT.mkdir(parents=True, exist_ok=True)
SR = 48000
raw = subprocess.run([str(FFMPEG), '-v', 'error', '-i', str(SOURCE),
    '-f', 'f32le', '-ac', '1', '-ar', str(SR), 'pipe:1'],
    check=True, capture_output=True).stdout
source = np.frombuffer(raw, dtype='<f4').astype(np.float64)

def band(samples, low, high):
    # 频域软边滤波，减少低频脚步重击，保留土粒的摩擦细节。
    pad = SR // 10
    padded = np.pad(samples, (pad, pad))
    freq = np.fft.rfftfreq(len(padded), 1 / SR)
    mask = (1 - np.exp(-(freq / low)**4)) * np.exp(-(freq / high)**6)
    return np.fft.irfft(np.fft.rfft(padded) * mask, n=len(padded))[pad:-pad]

def normalized(samples):
    return samples / max(float(np.sqrt(np.mean(samples**2))), 1e-9)

duration = 0.46
n = round(duration * SR)
t = np.arange(n) / SR
rng = np.random.default_rng(20261130)
# 从多个落脚后的土粒尾音取短片，交叉叠接成一次连续摩擦。
windows = [(0.615, 0.83), (1.175, 1.37), (0.315, 0.44)]
filtered = band(source, 480, 9800)
grain_size = round(0.032 * SR)
hop = round(0.006 * SR)
scrape = np.zeros(n + grain_size)
weight = np.zeros_like(scrape)
for start in range(0, round(0.435 * SR), hop):
    a, b = windows[int(rng.integers(len(windows)))]
    offset = rng.uniform(a, b - 0.04)
    # 小幅降调且每个片段略有变化，避免固定片段机械循环。
    rate = rng.uniform(0.80, 0.94)
    positions = offset * SR + np.arange(grain_size) * rate
    grain = np.interp(positions, np.arange(len(filtered)), filtered)
    grain = normalized(grain) * np.hanning(grain_size)
    scrape[start:start + grain_size] += grain
    weight[start:start + grain_size] += np.hanning(grain_size)
scrape = scrape[:n] / np.maximum(weight[:n], 0.3)
scrape = normalized(scrape)
envelope = np.interp(t, [0, .008, .035, .14, .28, .37, .43, .46],
    [0, .75, 1, .82, .48, .23, .04, 0])
scrape *= envelope

# 开头只保留一次较轻的落地触感，不重复拼成多次脚步。
impact_source = source[round(.582 * SR):round(.70 * SR)]
impact = np.interp(np.arange(round(.135 * SR)) * .83,
    np.arange(len(impact_source)), impact_source, right=0)
impact = normalized(band(impact, 100, 2100))
impact *= np.interp(np.arange(len(impact)) / SR,
    [0, .003, .014, .05, .10, .135], [0, .6, 1, .5, .12, 0])

mix = scrape * .15
mix[:len(impact)] += impact * .075
# 全局只做衰减防止削波，首尾短淡化避免数字爆音。
mix -= np.mean(mix)
mix *= np.minimum(t / .002, 1) * np.minimum((duration - t) / .012, 1)
mix *= min(1, .84 / max(abs(mix)))
pcm = np.round(np.clip(mix, -1, 1) * 32767).astype('<i2')
wav = OUT / 'slide_dirt_v1.wav'
with wave.open(str(wav), 'wb') as f:
    f.setnchannels(1)
    f.setsampwidth(2)
    f.setframerate(SR)
    f.writeframes(pcm.tobytes())
for ext, codec in [('ogg', ['-c:a', 'libvorbis', '-q:a', '6']),
                   ('mp3', ['-c:a', 'libmp3lame', '-b:a', '192k'])]:
    subprocess.run([str(FFMPEG), '-y', '-v', 'error', '-i', str(wav),
        *codec, str(OUT / ('slide_dirt_v1.' + ext))], check=True)

report = {
    'source': str(SOURCE), 'source_duration': len(source) / SR,
    'duration_seconds': len(pcm) / SR, 'sample_rate': SR, 'channels': 1,
    'peak_dbfs': float(20 * np.log10(max(abs(mix)))),
    'rms_dbfs': float(20 * np.log10(np.sqrt(np.mean(mix**2)))),
    'clipped_samples': int(np.count_nonzero(abs(mix) >= 1)),
    'source_windows': windows, 'seed': 20261130,
    'status': '候选音效，待用户试听；未接入游戏；原录音未改',
}
(OUT / 'processing.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
(OUT / '制作说明.txt').write_text(
    '滑铲踩土音效 v1（助手代做，待试听）\n'
    '仅使用用户提供的踩土录音，未下载其他素材。原文件未修改。\n'
    '处理：单次落地触感 + 多段土粒尾音交叉叠接 + 小幅降调 + 淡出。\n'
    '总长0.46秒，主摩擦约0.4秒，尾音逐渐收住。\n'
    'WAV：48kHz/16bit/单声道，可用于raylib；另附OGG和MP3试听版。\n'
    '已检查解码、长度、峰值和首尾淡化；实际听感待用户确认，尚未接入游戏。\n',
    encoding='utf-8')
assert report['clipped_samples'] == 0
assert abs(int(pcm[0])) <= 1 and abs(int(pcm[-1])) <= 1
print(json.dumps(report, ensure_ascii=False, indent=2))

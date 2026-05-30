"""
语音识别模块（STT: Speech-to-Text）
调用 OpenAI Whisper API，把 PCM 音频 → 文字

原理：把 PCM 原始音频包装成 WAV 格式，发给 Whisper API
"""
import io
import wave
from openai import OpenAI
from config import OPENAI_API_KEY

# 初始化客户端（类似 C 语言里的外设初始化）
_client = OpenAI(api_key=OPENAI_API_KEY)


def transcribe(pcm_bytes: bytes, sample_rate: int = 16000) -> str:
    """
    语音转文字

    参数:
        pcm_bytes: 原始 PCM 16bit 单声道音频数据
        sample_rate: 采样率

    返回:
        识别出的文字，没识别到就返回空字符串 ""
    """
    if len(pcm_bytes) < 3200:  # 少于 100ms 的音频，跳过
        return ""

    # 把 PCM 包装成 WAV 格式
    # WAV = 44 字节 RIFF 头 + PCM 原始数据
    wav_buffer = io.BytesIO()
    with wave.open(wav_buffer, "wb") as wav_file:
        wav_file.setnchannels(1)           # 单声道
        wav_file.setsampwidth(2)           # 16bit = 2 bytes
        wav_file.setframerate(sample_rate)
        wav_file.writeframes(pcm_bytes)

    wav_buffer.seek(0)

    try:
        transcript = _client.audio.transcriptions.create(
            model="whisper-1",
            file=("audio.wav", wav_buffer),
            language="zh",            # 中文（也支持 en, ja 等）
            response_format="text"    # 只要纯文本
        )
        return transcript.strip()

    except Exception as e:
        print(f"[STT] 识别失败: {e}")
        return ""


# ---- 简易测试（直接运行此文件） ----
if __name__ == "__main__":
    import sys
    if len(sys.argv) > 1:
        with open(sys.argv[1], "rb") as f:
            audio = f.read()
        result = transcribe(audio)
        print(f"识别结果: {result}")
    else:
        print("用法: python stt_engine.py <audio.wav>")

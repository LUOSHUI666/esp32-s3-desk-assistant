"""
Opus 编解码器封装
用 opuslib 库（C 语言 libopus 的 Python 绑定）
相当于 ESP32 端 AudioManager.h 里的 audio_opus_encode/decode
"""
import opuslib
from config import SAMPLE_RATE_IN, SAMPLE_RATE_OUT, OPUS_FRAME_SIZE_IN, OPUS_FRAME_SIZE_OUT


class OpusDecoder:
    """解码 ESP32 发来的 Opus 音频（16kHz 单声道）"""
    def __init__(self, sample_rate=SAMPLE_RATE_IN, channels=1):
        self._decoder = opuslib.Decoder(sample_rate, channels)
        self.frame_size = OPUS_FRAME_SIZE_IN

    def decode(self, opus_data: bytes) -> bytes:
        """Opus bytes → PCM 16bit bytes"""
        if not opus_data:
            return b""
        return self._decoder.decode(opus_data, self.frame_size)


class OpusEncoder:
    """编码 TTS 音频 PCM → Opus（24kHz 单声道，发回 ESP32）"""
    def __init__(self, sample_rate=SAMPLE_RATE_OUT, channels=1):
        self._encoder = opuslib.Encoder(
            sample_rate, channels, opuslib.APPLICATION_AUDIO
        )
        self.frame_size = OPUS_FRAME_SIZE_OUT

    def encode(self, pcm_data: bytes) -> bytes:
        """PCM 16bit bytes → Opus bytes"""
        if not pcm_data:
            return b""
        return self._encoder.encode(pcm_data, self.frame_size)

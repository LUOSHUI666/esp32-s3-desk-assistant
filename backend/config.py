"""
全局配置文件
相当于 C 语言的 Config.h
"""
import os

# ---- WebSocket 服务器 ----
WS_HOST = "0.0.0.0"   # 监听所有网卡，ESP32 才能连进来
WS_PORT = 8765

# ---- DeepSeek API（OpenAI 兼容格式）----
# 从环境变量读取 API Key，安全且方便
DEEPSEEK_API_KEY = os.getenv("DEEPSEEK_API_KEY", "你的deepseek-key填这里")
DEEPSEEK_BASE_URL = "https://api.deepseek.com/v1"
DEEPSEEK_MODEL = "deepseek-chat"

# ---- OpenAI Whisper API（语音识别）----
OPENAI_API_KEY = os.getenv("OPENAI_API_KEY", "你的openai-key填这里")

# ---- 音频参数（必须和 ESP32 Config.h 匹配）----
SAMPLE_RATE_IN = 16000      # 麦克风采样率
SAMPLE_RATE_OUT = 24000     # 喇叭播放采样率
FRAME_MS = 60               # 每帧时长（毫秒）
OPUS_FRAME_SIZE_IN = int(SAMPLE_RATE_IN * FRAME_MS / 1000)   # 960
OPUS_FRAME_SIZE_OUT = int(SAMPLE_RATE_OUT * FRAME_MS / 1000) # 1440

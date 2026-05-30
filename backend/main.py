"""
桌面助手后端 —— WebSocket 服务器

完整 AI 管线：
  ESP32 Opus 音频 → 解码 PCM → Whisper STT → DeepSeek 对话 → Edge TTS → Opus 编码 → ESP32

运行方法:
    cd backend
    pip install -r requirements.txt   （第一次需要安装依赖）
    set DEEPSEEK_API_KEY=你的key      （设置环境变量）
    set OPENAI_API_KEY=你的key
    python main.py
"""

import asyncio
import json
import uuid
import websockets
from audio_processor import OpusDecoder, OpusEncoder
from stt_engine import transcribe
from deepseek_client import chat_stream
from tts_engine import text_to_speech_stream
from config import WS_HOST, WS_PORT


# ============================================================
# 会话管理：一个 ESP32 连接对应一个 Session
# ============================================================
class Session:
    def __init__(self, websocket):
        self.websocket = websocket
        self.session_id = str(uuid.uuid4())[:8]
        self.audio_buffer = bytearray()      # 累积待识别的 PCM
        self.conversation_history = []       # DeepSeek 对话上下文
        self.opus_decoder = OpusDecoder(16000)
        self.opus_encoder = OpusEncoder(24000)
        self.is_listening = False
        self.abort = False


# 全局会话表（允许多个 ESP32 同时连接）
_sessions: dict[str, Session] = {}


# ============================================================
# WebSocket 连接处理
# ============================================================
async def handle_connection(websocket):
    """每当 ESP32 连接时被调用"""
    session = Session(websocket)
    _sessions[session.session_id] = session
    addr = websocket.remote_address
    print(f"[+] 连接: {addr}，会话: {session.session_id}")

    try:
        # 1. Hello 握手
        raw = await websocket.recv()
        hello = json.loads(raw)

        if hello.get("type") == "hello":
            print(f"    握手: {hello.get('audio_params', {})}")
            await websocket.send(json.dumps({
                "type": "hello",
                "session_id": session.session_id,
                "audio_params": {
                    "sample_rate": 24000,
                    "frame_duration": 60
                }
            }))

        # 2. 主消息循环
        async for message in websocket:
            if isinstance(message, str):
                await _handle_json(session, json.loads(message))
            else:
                await _handle_audio(session, message)

    except websockets.exceptions.ConnectionClosed:
        print(f"[-] 断开: {addr}")
    finally:
        _sessions.pop(session.session_id, None)


# ============================================================
# 消息处理
# ============================================================

async def _handle_json(session: Session, data: dict):
    """处理 JSON 控制消息"""
    msg_type = data.get("type")

    if msg_type == "listen" and data.get("state") == "start":
        session.is_listening = True
        session.audio_buffer.clear()
        print(f"[{session.session_id}] 开始录音")

    elif msg_type == "listen" and data.get("state") == "stop":
        session.is_listening = False
        print(f"[{session.session_id}] 停止录音，开始处理...")
        # 异步处理：不阻塞 WebSocket 事件循环
        asyncio.create_task(_process_utterance(session))

    elif msg_type == "abort":
        session.abort = True
        print(f"[{session.session_id}] 中断请求")


async def _handle_audio(session: Session, data: bytes):
    """处理二进制音频帧"""
    if not session.is_listening:
        return

    # 解析头部：[1B type][1B reserved][2B len BE][N bytes opus]
    if len(data) > 4:
        opus_len = (data[2] << 8) | data[3]
        opus_data = data[4:4 + opus_len]

        if opus_data:
            pcm = session.opus_decoder.decode(opus_data)
            session.audio_buffer.extend(pcm)


# ============================================================
# 核心 AI 管线
# ============================================================

async def _process_utterance(session: Session):
    """完整管道：STT → DeepSeek → TTS → 发送回 ESP32"""
    audio_bytes = bytes(session.audio_buffer)

    if len(audio_bytes) < 3200:  # 少于 100ms，可能没说话
        await _send_error(session, "没有检测到语音")
        return

    # ---- 第一步：语音识别 ----
    print(f"[{session.session_id}] STT 识别中...")
    text = transcribe(audio_bytes, 16000)
    print(f"[{session.session_id}] 识别结果: {text}")

    if not text:
        await _send_error(session, "没有识别到内容")
        return

    await session.websocket.send(json.dumps({
        "type": "stt", "text": text
    }))

    # ---- 第二步：DeepSeek 流式对话 ----
    print(f"[{session.session_id}] DeepSeek 思考中...")
    full_response = ""

    for chunk in chat_stream(text, session.conversation_history):
        if session.abort:
            session.abort = False
            return
        full_response += chunk
        # 流式发送每个文字片段给 ESP32 显示
        await session.websocket.send(json.dumps({
            "type": "llm", "text": chunk
        }))

    # 保存对话历史（最多保留最近 10 轮）
    session.conversation_history.append({"role": "user", "content": text})
    session.conversation_history.append({"role": "assistant", "content": full_response})
    if len(session.conversation_history) > 20:
        session.conversation_history = session.conversation_history[-20:]

    # ---- 第三步：TTS 语音合成 ----
    print(f"[{session.session_id}] TTS 生成中...")

    # 通知 ESP32 准备播放
    await session.websocket.send(json.dumps({
        "type": "tts", "state": "start"
    }))

    # 流式发送 Opus 音频
    async for opus_chunk in text_to_speech_stream(full_response):
        if session.abort:
            session.abort = False
            break
        # 打包二进制音频帧（和 ESP32 发给我们的格式一致）
        header = bytes([
            0x00, 0x00,
            (len(opus_chunk) >> 8) & 0xFF,
            len(opus_chunk) & 0xFF
        ])
        await session.websocket.send(header + opus_chunk)

    # 通知 ESP32 播放完毕
    await session.websocket.send(json.dumps({
        "type": "tts", "state": "stop"
    }))

    print(f"[{session.session_id}] 处理完成")


async def _send_error(session: Session, message: str):
    """发送错误消息给 ESP32"""
    await session.websocket.send(json.dumps({
        "type": "error",
        "message": message
    }))


# ============================================================
# 启动服务器
# ============================================================
async def main():
    print("=" * 50)
    print("  桌面助手后端服务器")
    print(f"  地址: ws://{WS_HOST}:{WS_PORT}")
    print("  按 Ctrl+C 停止")
    print("=" * 50)

    async with websockets.serve(handle_connection, WS_HOST, WS_PORT):
        # asyncio.Future() = 永远不会完成的等待 = 服务器永远运行
        await asyncio.Future()


if __name__ == "__main__":
    try:
        asyncio.run(main())
    except KeyboardInterrupt:
        print("\n服务器已停止")

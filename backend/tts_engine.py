"""
语音合成模块（TTS: Text-to-Speech）
用 Microsoft Edge TTS（免费、中文自然）

原理：调用微软的在线 TTS WebSocket 服务，拿到 PCM 音频，编码为 Opus
"""
import edge_tts
from audio_processor import OpusEncoder

# 声音选择
# 晓晓 = 自然中文女声（最推荐）
# 云希 = 中文男声
# 也可用: zh-CN-XiaoyiNeural, zh-CN-YunyangNeural
VOICE = "zh-CN-XiaoxiaoNeural"


async def text_to_speech_stream(text: str):
    """
    流式文本转语音

    async def = 异步函数（在"等网络"时让出 CPU）
    yield = 返回一个值并暂停，下次从这里继续

    参数:
        text: 要朗读的文字

    返回:
        generator —— 每次 yield 一段 Opus 音频数据
    """
    encoder = OpusEncoder(sample_rate=24000)
    communicate = edge_tts.Communicate(text, VOICE)

    pcm_buffer = bytearray()

    async for chunk in communicate.stream():
        if chunk["type"] == "audio":
            # 累积 PCM 音频数据
            pcm_buffer.extend(chunk["data"])

        elif chunk["type"] == "WordBoundary":
            # 遇到句子边界，把已累积的 PCM 编码为 Opus 发送
            # 这样 ESP32 一边收一边播，降低延迟
            if len(pcm_buffer) >= 1920:  # 至少 40ms
                opus_data = encoder.encode(bytes(pcm_buffer))
                if opus_data:
                    yield opus_data
                pcm_buffer.clear()

    # 发送最后一段
    if len(pcm_buffer) > 0:
        opus_data = encoder.encode(bytes(pcm_buffer))
        if opus_data:
            yield opus_data


async def text_to_speech_full(text: str) -> bytes:
    """非流式版本——返回完整 Opus 音频（用于调试）"""
    all_opus = bytearray()
    async for chunk in text_to_speech_stream(text):
        all_opus.extend(chunk)
    return bytes(all_opus)


# ---- 简易测试 ----
async def _test():
    import sys
    text = sys.argv[1] if len(sys.argv) > 1 else "你好，我是小德。"
    print(f"合成: {text}")
    audio = await text_to_speech_full(text)
    print(f"生成 {len(audio)} 字节 Opus 音频")
    with open("test_tts.opus", "wb") as f:
        f.write(audio)
    print("已保存到 test_tts.opus")

if __name__ == "__main__":
    import asyncio
    asyncio.run(_test())

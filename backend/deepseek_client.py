"""
DeepSeek API 客户端
大模型对话（OpenAI 兼容接口，直接用 openai 库）

流式响应：边生成边返回，不等全部完成
"""
from openai import OpenAI
from config import DEEPSEEK_API_KEY, DEEPSEEK_BASE_URL, DEEPSEEK_MODEL

_client = OpenAI(
    api_key=DEEPSEEK_API_KEY,
    base_url=DEEPSEEK_BASE_URL    # 指向 api.deepseek.com
)

# 系统提示词：告诉 AI "你是谁"
SYSTEM_PROMPT = (
    "你是一个桌面智能助手，叫"小德"。"
    "你的回复会被语音朗读出来，所以："
    "1. 回答要简洁，每句不超过 50 字"
    "2. 用自然的口语，像朋友聊天"
    "3. 不知道就说不知道，不要编造"
    "4. 用户说中文，你用中文回复"
)


def chat_stream(user_text: str, history: list = None):
    """
    和 DeepSeek 对话（流式——一个字一个字返回）

    参数:
        user_text: 用户说的话
        history: 之前的对话 [{"role":"user","content":"..."}, ...]

    返回:
        generator —— 每次 yield 一小段文字
    """
    if history is None:
        history = []

    messages = [
        {"role": "system", "content": SYSTEM_PROMPT},
        *history,
        {"role": "user", "content": user_text}
    ]

    try:
        response = _client.chat.completions.create(
            model=DEEPSEEK_MODEL,
            messages=messages,
            max_tokens=1024,
            temperature=0.7,
            stream=True       # 开启流式
        )

        for chunk in response:
            delta = chunk.choices[0].delta
            if delta.content:
                yield delta.content

    except Exception as e:
        print(f"[DeepSeek] API 错误: {e}")
        yield "抱歉，出错了。"


def chat_full(user_text: str, history: list = None) -> str:
    """非流式版本——用于测试"""
    full = ""
    for chunk in chat_stream(user_text, history):
        full += chunk
    return full


# ---- 简易测试 ----
if __name__ == "__main__":
    import sys
    query = sys.argv[1] if len(sys.argv) > 1 else "你好，介绍一下你自己"
    print(f"你: {query}")
    print("小德: ", end="", flush=True)
    for chunk in chat_stream(query):
        print(chunk, end="", flush=True)
    print()

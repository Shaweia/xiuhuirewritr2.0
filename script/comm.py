
def test_proxy(proxy):
    """
    测试代理 IP 是否可用

    参数:
        proxy (str): 代理 IP 和端口（格式为 "ip:port"）

    返回:
        bool: 代理是否可用
    """
    try:
        # 使用代理 IP 发送测试请求
        proxies = {
            "http": f"http://{proxy}",
            "https": f"http://{proxy}",
        }
        # 修改为使用百度进行测试
        response = requests.get("https://www.baidu.com", proxies=proxies, timeout=5)
        response.raise_for_status()
        logger.info(f"代理 {proxy} 测试成功，返回状态码: {response.status_code}")
        return True
    except Exception as e:
        logger.warning(f"代理 {proxy} 测试失败：{e}")
        return False



def get_proxy_from_api(ip_api, retry_delay=1):
    """
    从 IP API 获取代理 IP 和端口，确保返回可用的代理 IP

    参数:
        ip_api (str): IP API 的 URL
        retry_delay (int): 重试延迟时间（秒），默认为 1

    返回:
        str: 可用的代理 IP 和端口（格式为 "ip:port"）
    """
    while True:
        try:
            # 发送请求获取代理 IP
            response = requests.get(ip_api, timeout=5)
            response.raise_for_status()  # 检查请求是否成功
            raw_data = response.text.strip()  # 获取原始数据并去除空白字符
            logger.info(f"API 返回的原始数据: {raw_data}")  # 打印原始数据

            # 解析原始数据（假设格式为 "ip:port"）
            if ":" in raw_data:
                ip, port = raw_data.split(":")
                proxy = f"{ip}:{port}"

                # 测试代理 IP 是否可用
                if test_proxy(proxy):
                    return proxy
                else:
                    logger.warning(f"代理 {proxy} 不可用，继续获取新的代理 IP")
            else:
                logger.warning(f"从 {ip_api} 获取的代理格式无效：{raw_data}")
        except Exception as e:
            logger.error(f"请求 {ip_api} 失败：{e}")

        # 延迟一段时间后重试
        logger.info(f"等待 {retry_delay} 秒后重试...")
        time.sleep(retry_delay)

import os
import re
import sys
import asyncio
import random
import requests
import logging
from pathlib import Path

# ========== 日志配置 ==========
logger = logging.getLogger("crawler")
logger.setLevel(logging.INFO)

stream_handler = logging.StreamHandler(sys.stderr)
stream_handler.setFormatter(logging.Formatter('[PYTHON] %(asctime)s %(levelname)s: %(message)s'))
logger.addHandler(stream_handler)

file_handler = logging.FileHandler("crawler.log", encoding="utf-8")
file_handler.setFormatter(logging.Formatter('%(asctime)s %(levelname)s: %(message)s'))
logger.addHandler(file_handler)

# ========== 工具函数 ==========
def extract_article_id(url):
    # 匹配 toutiao 的 article id
    match = re.search(r'/article/(\d+)', url)
    if match:
        return match.group(1)
    return None
    
def get_proxy_from_api(ip_api):
    if not ip_api:
        return None
    try:
        resp = requests.get(ip_api, timeout=5)
        if resp.status_code == 200:
            ip = resp.text.strip()
            logger.info(f"从API获取到代理IP: {ip}")
            return ip
        elif resp.status_code == 407:
            logger.error(f"获取代理IP失败，状态码: {resp.status_code}（需要身份验证，终止程序）")
            raise SystemExit("代理API返回407白名单问题，终止程序")
        else:
            logger.warning(f"获取代理IP失败，状态码: {resp.status_code}")
    except Exception as e:
        logger.error(f"获取代理IP异常: {e}")
        #raise SystemExit(f"获取代理IP异常: {e}")
    return None


def save_article(article_id, title, content, images):
    # 创建文件夹
    save_dir = os.path.join(os.getcwd(), article_id)
    os.makedirs(save_dir, exist_ok=True)

    # 保存文案
    # 文件名去除特殊符号，避免windows非法字符
    safe_title = re.sub(r'[\\/:*?"<>|]', '_', title)
    txt_path = os.path.join(save_dir, f"{safe_title}.txt")
    with open(txt_path, "w", encoding="utf-8") as f:
        f.write(content)

    # 保存图片
    for idx, img_url in enumerate(images, 1):
        try:
            resp = requests.get(img_url, timeout=10)
            if resp.status_code == 200:
                ext = '.jpg'  # 可以根据 img_url 结尾判断扩展名
                img_path = os.path.join(save_dir, f"{idx}{ext}")
                with open(img_path, "wb") as img_file:
                    img_file.write(resp.content)
        except Exception as e:
            logger.warning(f"下载图片失败: {img_url}, {e}")


class PlaywrightCrawler:
    def __init__(self, ip_api, word_count_filter=300, image_count_filter=3, issave=1):
        self.ip_api = ip_api
        self.word_count_filter = int(word_count_filter)
        self.image_count_filter = int(image_count_filter)
        self.issave = int(issave)
        self.edge_path = self._get_browser_path()

    def _get_browser_path(self):
        # exe/python.exe 所在目录
        exe_dir = os.path.dirname(os.path.abspath(sys.executable))
        shell_path = os.path.join(exe_dir, "../chromium_headless_shell", "headless_shell.exe")
        if Path(shell_path).exists():
            logger.info(f"检测到浏览器路径: {shell_path}")
            return shell_path.replace("\\", "/")
        # 兼容脚本目录（如调试时直接运行脚本）
        script_dir = os.path.dirname(os.path.abspath(__file__))
        shell_path2 = os.path.join(script_dir, "../chromium_headless_shell", "headless_shell.exe")
        if Path(shell_path2).exists():
            logger.info(f"检测到浏览器路径: {shell_path2}")
            return shell_path2.replace("\\", "/")
        logger.error(f"未找到 headless_shell.exe，已检查路径: {shell_path} 和 {shell_path2}")
        raise FileNotFoundError(f"未找到 headless_shell.exe，已检查路径: {shell_path} 和 {shell_path2}")



    async def get_real_images(self, page, article_content):
        img_elements = await article_content.query_selector_all("img")
        real_images = []
        for img in img_elements:
            data_src = await img.get_attribute("data-src")
            if data_src:
                await page.evaluate("""(img) => { img.src = img.dataset.src || img.src; }""", img)
                await page.wait_for_selector("img[src]:not([src^='data:image'])")
                final_src = await img.get_attribute("src")
                if final_src:
                    real_images.append(final_src)
        return real_images

    async def _find_article_content(self, page):
        selectors = [
            "[class$='-content'][style*='position:static']",
            "[class$='-content']"
        ]
        for selector in selectors:
            element = await page.query_selector(selector)
            if element:
                return element
        return None

    async def _remove_meta_tags(self, page):
        try:
            await page.evaluate("""
                var metaElements = document.querySelectorAll("[class$='-meta']");
                metaElements.forEach(function(element) { element.remove(); });
            """)
        except Exception as e:
            logger.warning(f"移除 *-meta 标签失败: {str(e)}")

    async def get_content(self, url):
        if not self.edge_path:
            raise ValueError("Edge 可执行文件路径未提供或无效")
        try:
            from playwright.async_api import async_playwright
            async with async_playwright() as p:
                browser = await p.chromium.launch(executable_path=self.edge_path, headless=True)
                proxy = get_proxy_from_api(self.ip_api)
                logger.info(f"使用代理 IP: {proxy}")
                headers = {
                    "User-Agent": "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/91.0.4472.124 Safari/537.36",
                    "Accept": "text/html,application/xhtml+xml,application/xml;q=0.9,image/webp,image/apng,*/*;q=0.8",
                    "Accept-Language": "zh-CN,zh;q=0.9,en;q=0.8",
                    "Referer": "https://www.toutiao.com/",
                    "Connection": "keep-alive",
                }
                context = await browser.new_context(
                    user_agent=headers["User-Agent"],
                    extra_http_headers=headers,
                    proxy={"server": f"http://{proxy}"} if proxy else None
                )
                page = await context.new_page()
                logger.info(f"开始访问URL: {url}")
                await page.goto(url, timeout=60000)
                await page.wait_for_load_state("networkidle", timeout=60000)
                await asyncio.sleep(random.uniform(2, 5))
                await page.evaluate("window.scrollBy(0, document.body.scrollHeight / 2);")
                try:
                    h1_element = await page.query_selector("h1")
                    title = await h1_element.inner_text() if h1_element else ""
                except Exception:
                    title = ""
                article_content = await self._find_article_content(page)
                if not article_content:
                    logger.error("找不到文章内容区域")
                    return None
                await self._remove_meta_tags(page)
                content_text = await article_content.inner_text()
                logger.info(f"已获取文章内容（前100字符）: {content_text[:100]}...")
                if len(content_text) < self.word_count_filter:
                    logger.warning(f"文章内容少于{self.word_count_filter}字，不符合条件。")
                    return None
                image_links = await self.get_real_images(page, article_content)
                if len(image_links) < self.image_count_filter:
                    logger.warning(f"图片链接少于{self.image_count_filter}个，不符合条件。")
                    return None
                await context.close()
                logger.info(f"爬取成功，标题: {title}，图片数: {len(image_links)}")
                article_id = extract_article_id(url)
                if not article_id:
                    logger.warning("无法从URL提取article_id，跳过保存")
                else:
                    if self.issave:
                        save_article(article_id, title, content_text, image_links)
                        logger.info(f"已保存文案和图片到文件夹: {article_id}")
                return {
                    "title": title,
                    "content": content_text,
                    "images": image_links
                }
        except Exception as e:
            import traceback
            logger.error(f"获取文章失败: {str(e)}\n{traceback.format_exc()}")
            return None

# ========== 命令行入口 ==========
if __name__ == "__main__":
    import argparse, json
    parser = argparse.ArgumentParser()
    parser.add_argument("--url", required=True)
    parser.add_argument("--word_filter", type=int, default=300)
    parser.add_argument("--img_filter", type=int, default=3)
    parser.add_argument("--proxy_api", type=str, default="")
    parser.add_argument("--is_save", type=int, default=1)  # 保存
    args = parser.parse_args()
    logger.error(f"获取参数: {args}")
    crawler = PlaywrightCrawler(
        ip_api=args.proxy_api,
        word_count_filter=args.word_filter,
        image_count_filter=args.img_filter,
        issave=args.is_save
    )
    result = asyncio.run(crawler.get_content(args.url))
    print(json.dumps(result, ensure_ascii=False))

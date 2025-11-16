#!/usr/bin/env python
# -*- coding: utf-8 -*-
"""
数据库保存脚本
使用 pymysql 连接 MySQL 数据库并保存文章数据
"""

import sys
import json
import logging
from pathlib import Path

# 日志配置
logging.basicConfig(
    level=logging.INFO,
    format='[PYTHON DB] %(asctime)s %(levelname)s: %(message)s',
    handlers=[
        logging.StreamHandler(sys.stderr),
        logging.FileHandler("db_saver.log", encoding="utf-8")
    ]
)
logger = logging.getLogger("db_saver")

try:
    import pymysql
except ImportError:
    logger.error("pymysql 未安装，请运行: pip install pymysql")
    sys.exit(1)


def ensure_tables(connection):
    """确保数据库表存在"""
    cursor = connection.cursor()
    
    # 创建文章表
    create_articles_table = """
    CREATE TABLE IF NOT EXISTS articles (
        id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT COMMENT '主键ID',
        url VARCHAR(500) NOT NULL COMMENT '原文链接',
        title VARCHAR(500) NOT NULL DEFAULT '' COMMENT '文章标题',
        author VARCHAR(100) NOT NULL DEFAULT '' COMMENT '作者',
        content TEXT NOT NULL COMMENT '文章正文内容',
        images JSON COMMENT '图片链接列表（JSON格式）',
        word_count INT UNSIGNED NOT NULL DEFAULT 0 COMMENT '字数统计',
        image_count INT UNSIGNED NOT NULL DEFAULT 0 COMMENT '图片数量',
        status VARCHAR(50) NOT NULL DEFAULT 'pending' COMMENT '处理状态',
        remark VARCHAR(500) DEFAULT '' COMMENT '备注信息',
        created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP COMMENT '创建时间',
        updated_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP COMMENT '更新时间',
        crawled_at TIMESTAMP NULL COMMENT '爬取时间',
        PRIMARY KEY (id),
        UNIQUE KEY uk_url (url(255)),
        KEY idx_author (author),
        KEY idx_status (status),
        KEY idx_created_at (created_at)
    ) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='文章表';
    """
    
    try:
        cursor.execute(create_articles_table)
        connection.commit()
        logger.info("articles 表已确保存在")
    except Exception as e:
        logger.error(f"创建 articles 表失败: {e}")
        return False
    
    # 创建AI处理内容表（可选）
    create_ai_content_table = """
    CREATE TABLE IF NOT EXISTS article_ai_content (
        id BIGINT UNSIGNED NOT NULL AUTO_INCREMENT COMMENT '主键ID',
        article_id BIGINT UNSIGNED NOT NULL COMMENT '关联文章ID',
        ai_content TEXT NOT NULL COMMENT 'AI处理后的内容',
        ai_title VARCHAR(500) DEFAULT '' COMMENT 'AI处理后的标题',
        prompt_used VARCHAR(200) DEFAULT '' COMMENT '使用的指令名称',
        created_at TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP COMMENT '创建时间',
        PRIMARY KEY (id),
        KEY idx_article_id (article_id),
        CONSTRAINT fk_article_ai FOREIGN KEY (article_id) REFERENCES articles(id) ON DELETE CASCADE
    ) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='AI处理内容表';
    """
    
    try:
        cursor.execute(create_ai_content_table)
        connection.commit()
        logger.info("article_ai_content 表已确保存在")
    except Exception as e:
        logger.warning(f"创建 article_ai_content 表失败（不影响主功能）: {e}")
    
    cursor.close()
    return True


def save_article(config, article_data):
    """
    保存文章到数据库
    
    Args:
        config: 数据库配置字典 {host, port, database, username, password}
        article_data: 文章数据字典 {url, title, author, content, images, status, remark}
    
    Returns:
        bool: 成功返回 True，失败返回 False
    """
    try:
        # 连接数据库
        connection = pymysql.connect(
            host=config['host'],
            port=config['port'],
            user=config['username'],
            password=config['password'],
            database=config['database'],
            charset='utf8mb4',
            cursorclass=pymysql.cursors.DictCursor,
            autocommit=False
        )
        
        # 确保表存在
        if not ensure_tables(connection):
            connection.close()
            return False
        
        cursor = connection.cursor()
        
        # 检查是否已存在
        check_sql = "SELECT id FROM articles WHERE url = %s"
        cursor.execute(check_sql, (article_data['url'],))
        existing = cursor.fetchone()
        
        # 准备数据
        url = article_data.get('url', '')
        title = article_data.get('title', '')
        author = article_data.get('author', '')
        content = article_data.get('content', '')
        images = article_data.get('images', [])
        status = article_data.get('status', 'crawled')
        remark = article_data.get('remark', '')
        
        word_count = len(content)
        image_count = len(images)
        images_json = json.dumps(images, ensure_ascii=False)
        
        if existing:
            # 更新现有记录
            update_sql = """
            UPDATE articles 
            SET title = %s, author = %s, content = %s, images = %s,
                word_count = %s, image_count = %s, status = %s, remark = %s,
                crawled_at = NOW(), updated_at = NOW()
            WHERE url = %s
            """
            cursor.execute(update_sql, (
                title, author, content, images_json,
                word_count, image_count, status, remark,
                url
            ))
        else:
            # 插入新记录
            insert_sql = """
            INSERT INTO articles 
            (url, title, author, content, images, word_count, image_count, status, remark, crawled_at)
            VALUES (%s, %s, %s, %s, %s, %s, %s, %s, %s, NOW())
            """
            cursor.execute(insert_sql, (
                url, title, author, content, images_json,
                word_count, image_count, status, remark
            ))
        
        connection.commit()
        cursor.close()
        connection.close()
        
        logger.info(f"文章保存成功: {url}")
        return True
        
    except pymysql.Error as e:
        logger.error(f"数据库操作失败: {e}")
        return False
    except Exception as e:
        logger.error(f"保存文章异常: {e}")
        return False


def main():
    """主函数：从标准输入读取JSON配置和数据"""
    if len(sys.argv) > 1 and sys.argv[1] == "--test":
        # 测试模式：测试数据库连接
        try:
            import json
            config_json = sys.stdin.read()
            config = json.loads(config_json)
            
            connection = pymysql.connect(
                host=config['host'],
                port=config['port'],
                user=config['username'],
                password=config['password'],
                database=config['database'],
                charset='utf8mb4'
            )
            connection.close()
            print(json.dumps({"status": "ok", "message": "连接成功"}))
            return 0
        except Exception as e:
            print(json.dumps({"status": "error", "message": str(e)}))
            return 1
    
    # 正常模式：保存文章
    try:
        input_json = sys.stdin.read()
        data = json.loads(input_json)
        
        config = data['config']
        article_data = data['article']
        
        success = save_article(config, article_data)
        
        if success:
            print(json.dumps({"status": "ok", "message": "保存成功"}))
            return 0
        else:
            print(json.dumps({"status": "error", "message": "保存失败"}))
            return 1
            
    except Exception as e:
        logger.error(f"处理失败: {e}")
        print(json.dumps({"status": "error", "message": str(e)}))
        return 1


if __name__ == "__main__":
    sys.exit(main())


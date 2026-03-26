

# ldllq

## 介绍

ldllq（老大浏览器）是一款基于 Qt 和 Chromium Embedded Framework (CEF) 构建的高性能网页浏览器，旨在为用户提供极速、流畅且高效的浏览体验。

## 软件架构

ldllq 采用模块化架构设计，主要包含以下核心组件：

- **BrowserWindow** - 浏览器窗口管理，处理页面导航
- **CEFBridge** - CEF 桥接层，集成 Chromium 内核
- **TabManager** - 标签页管理（支持多标签浏览）
- **DevToolsManager** - Chrome 开发者工具管理
- **ExtensionManager** - 浏览器扩展管理
- **HistoryManager** - 浏览历史管理
- **BookmarkManager** - 书签管理
- **DownloadManager** - 下载管理
- **SettingsManager** - 设置管理
- **CrashReporter** - 崩溃报告与日志系统
- **I18nManager** - 国际化支持

## 功能特性

### 核心浏览
- 基于 CEF 内核的极速网页渲染
- 多标签页浏览支持
- 页面导航功能

### 开发工具
- 内置 Chrome 开发者工具
- 支持远程调试

### 数据管理
- 浏览历史记录管理与搜索
- 书签收藏夹管理
- 下载任务管理

### 扩展支持
- 扩展程序加载与管理
- Manifest V3 扩展支持

### 系统集成
- 崩溃报告收集
- 日志系统（支持日志轮转）
- 多语言国际化支持

## 安装教程

1. 确保系统已安装 Qt 开发环境
2. 安装 Chromium Embedded Framework (CEF) 依赖
3. 克隆项目仓库
4. 使用 Qt Creator 或 qmake 编译项目

## 使用说明

1. 运行编译后的可执行文件
2. 在地址栏输入网址进行浏览
3. 使用书签功能收藏常用网站
4. 通过开发者工具进行网页调试

## 项目结构

```
ldllq/
├── BrowserWindow.cpp/.h    # 浏览器窗口
├── CEFBridge.cpp/.h        # CEF 桥接
├── CrashReporter.cpp       # 崩溃报告与日志
├── DevToolsManager.cpp/.h  # 开发者工具
├── ExtensionManager.cpp/.h # 扩展管理
├── HistoryManager.cpp      # 历史与书签
├── I18nManager.cpp/.h      # 国际化
├── SettingsManager.cpp/.h  # 设置管理
├── TabManager.h            # 标签页管理
└── main.cpp                # 程序入口
```

## 参与贡献

1. Fork 本仓库
2. 新建 Feat_xxx 分支
3. 提交代码
4. 新建 Pull Request

## 开源协议

本项目具体协议请参考仓库中的 LICENSE 文件。
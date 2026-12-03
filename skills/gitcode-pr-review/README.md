# gitcode-pr-review

用于在本地仓库中结合 `skills/gitcode-pr-review` skill 检视 GitCode PR。

## 使用前准备

1. 使用 VS Code 等工具打开本项目。
2. 配置仓内的 `skills/gitcode-pr-review/config.json`。

示例：

```json
{
  "gitcode_token": "你的 GitCode Token",
  "https_proxy": ""
}
```

说明：

- `gitcode_token` 为必填，即访问令牌，**<span style="color:#e60000;">注意读写权限最小化</span>**。
- `https_proxy` 为可选项，如当前环境不需要代理可留空。

## 使用流程

### 方式一：先加载 skill，再发起检视

在对话框输入：

```text
将项目下skills\gitcode-pr-review加载到本地skill中
```

加载成功后，再输入：

```text
检视<pr链接>
```

### 方式二：无需加载 skill，直接使用

在对话框直接输入：

```text
使用项目下skills\gitcode-pr-review检视<pr链接>
```

## 补充说明

- `pr链接` 可以替换为实际的 GitCode PR 链接。
- 建议优先确认 `config.json` 已正确填写后再开始检视。

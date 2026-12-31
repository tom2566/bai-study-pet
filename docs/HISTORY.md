# 4.0 之前的开发分支与版本

此表记录 4.0 整合前的 20 个远程分支。分支名用于查找旧文档，完整提交号用于还原当时的源码。下载旧程序请使用下方对应的 Release，预览版的存档位置与启动选项可能不同。

## 版本与回退入口

| 版本 | 当时的用途 |
| --- | --- |
| [3.0](https://github.com/tom2566/bai-study-pet/releases/tag/v3.0) | 上一代稳定版，提交 `d7b6f1759afe1f67d6d8a02bd107d21ce9231735` |
| [4.0 Atelier](https://github.com/tom2566/bai-study-pet/releases/tag/v4.0-preview21-atelier) | 月信互动预览 |
| [4.0 P23](https://github.com/tom2566/bai-study-pet/releases/tag/v4.0-preview23-moonlight) | 掌心星航预览 |
| [4.0 P25](https://github.com/tom2566/bai-study-pet/releases/tag/v4.0-preview25-heartstar) | 接星与手臂联动预览 |
| [4.0 P26](https://github.com/tom2566/bai-study-pet/releases/tag/v4.0-preview26-cradle) | 手指与收腕预览 |
| [4.0 P28](https://github.com/tom2566/bai-study-pet/releases/tag/v4.0-preview28-lilt) | 眼睑遮挡与坐姿预览 |

P27 与 P29 均有单独的源码提交。P27 振翼拾星保存在 [`d2ba54b`](https://github.com/tom2566/bai-study-pet/commit/d2ba54b26b7b6f48e88e4fee16d912f953a1c376)，P29 见下表。

## 原生程序的演进

3.0 是旧版 `main` 与 P29 的共同祖先。自此至整合前，`main` 独有 3 个提交，只涉及 `README.md`、`AGENTS.md`、`CODEX_HANDOFF.md` 和 `latest.json`。P29 一侧独有 52 个提交，包含下表从 P16 至 P28 的全部提交历史。旧分支重复合入会重新带回过时的菜单、资源或版本号。整合时以 P29 的程序和素材为起点，单独更新主线的文档及下载入口。

| 原分支 | 整合前的末次提交 | 主要成果 |
| --- | --- | --- |
| `main` | `920e3b2fd2a5ee1a06ed479351dffa9090bb09d7` | 3.0 源码与旧版推荐清单 |
| `dev/bai-4-art` | `12074e928b1cb82e2e6f328508cf0b8d730c3898` | 换装、展卷与舒展龙翼 |
| `exp/p17-life-motion` | `c31c28704816ce4dcd85b08f4f64755217ec1329` | 摸头反馈、局部网格 |
| `exp/p18-motion-rig` | `a19da3a1fc8ec51a654acc409599518edb222308` | 坐姿手臂与击掌 |
| `exp/p19-breakthrough` | `7bfe82799029e9ab4b99a51d30b14844719e3be6` | 分段腿部、面部过渡、飞行与预加载 |
| `exp/p20-fullbody-lab` | `15d6bfe352594e8b203f08488a454c04ffdca00e` | 空间互动、飞行调度与程序版本资源 |
| `exp/p21-authored-motion` | `e6311bbd66d540752dde1a35cdfe0864962ac920` | 伸手、飞行与停靠 |
| `exp/atelier-art-first` | `491c96a7bc344f73041d85735ee6247e88af1573` | 月信原画及互动 |
| `exp/p23-moonlight` | `715d4fcd4684631d9be68b425bdc420f741954a1` | 掌心星航、龙翼和尾巴 |
| `exp/p24-life` | `c235ba95f5d529a15892ea13536326d4d8a66a22` | 手腕、靴子、微笑与启动造型选择 |
| `exp/p25-starlight` | `a7584347005c91a2f5b4b0727e184fc480d252c6` | 双手接星、分腿、可选 D3D11 渲染 |
| `exp/p26-cradle` | `440180d0638b1e1e02d1cb6e3923716741682619` | 收指、回腕与动作跟随 |
| `exp/p28-lilt` | `3c5c25ed79b67160be03e9aa43f9faba40ba5ec0` | 继承 P27 振翼，修正眼睑、裙边与坐姿 |
| `fix/p29-hands-legs` | `174f4e7d0f20210c7345f6ee15bf791089e72a5e` | 三套近景托腮手、飞行与坐姿双腿 |

## 独立美术与旧发布流程

Nocturne 从 Atelier 分出，半身模型和后续全身模型共涉及 116 个文件，全部位于 `experiments/`。可参考分层和关节做法，但模型采用独立的绘制坐标与浏览器运行时，且全身实验的说明保留了原画未通过审美验收的记录。保留其原画、模型、导出脚本和验证记录，避免引入第二套运行时。

四个发布分支各自仅新增一个 GitHub Actions 工作流。它们记录了旧版打包与校验方法，其中固定的目标版本、构建编号和校验值只适用于当次发布。P28 的发布分支从 `64b1858` 分出，工作流实际指向修正中文编码后的 `3c5c25e`，复现 P28 应使用对应发行标签。

| 原分支 | 整合前的末次提交 | 归档内容 |
| --- | --- | --- |
| `exp/nocturne-part-model` | `ba155d7a03483c3c232235b25cca3d3d22e14eec` | 离线半身模型、眼睑和口型 |
| `exp/nocturne-fullbody-rig` | `0268ead9ded0549e8c578384212375cbaa094843` | 含半身历史、全身肢体和图层实验 |
| `release/atelier-download` | `951fcf134426b49bab419dfcbde8987c362d781a` | `publish-atelier.yml` |
| `release/p25-heartstar` | `eb739e52d25d3d28de9863eadc5643b9569d75ab` | `heartstar.yml` |
| `release/p26-cradle` | `8ec8bdac5650b923f0e6460f28ab73815b1c7b4c` | `cradle.yml` |
| `release/p28-lilt` | `593143c30a309f5a6efc34f9ffa4fc1904a05a11` | `lilt.yml` |

## 归档规则

4.0 正式发布后，历史开发分支的归档标签采用 `archive/pre4/原分支全名`，例如 `archive/pre4/fix/p29-hands-legs`。删除分支前须逐项比对标签与上表提交。原 main 保留在合并提交的第一条父线。历史 Release 和原始发行标签保持不变。[旧版根目录说明](history/) 仅供考证，里面的程序名称、相对链接、启动项和存档位置可能已经过时。

## 还原历史源码

在完整克隆的仓库中，使用独立工作目录核对历史版本。以下命令以 P29 为例，其他版本换用表中的完整提交号与新的空目录名即可。旧版程序与存档分开测试，先备份现有用户数据。

```powershell
git fetch origin --tags
git show --no-patch --oneline 174f4e7d0f20210c7345f6ee15bf791089e72a5e
git worktree add --detach ../bai-p29 174f4e7d0f20210c7345f6ee15bf791089e72a5e
```

后续开发从 `main` 创建短期分支。正式版本以 `v主版本.次版本.修订号` 标记，预发行可加 `-rc.1` 等后缀。归档前核对分支最后提交与可恢复的标签或主线历史，若分支已前进，应先重新审查新增内容。

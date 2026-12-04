# ZRTerm 1.1 — ストア更新記録

## 現在の状態：ストア1.1更新の正式配信完了

**2026-12-04 16:31 JST、ストア1.1更新の正式配信完了を確認しました。[ストア更新PR #1296](https://github.com/CardputerZero/packages/pull/1296)は公式validate成功後、同日16:27:55 JST（07:27:55 UTC）にMERGEDとなり、Update APT Indexも16:31 JSTまでに成功しました。** 両地域の公開registry・APT・実download URLのDEBと公式6画像を照合済みです。以下の16:27の「未確認」はPR作成直後の当時の記録であり、現在の状態ではありません。

2026-12-04、ユーザーが1.1の短い実機確認項目1・2を実施済み・OKと報告し、リリースを依頼しました。16:12 JSTに掲載文案と画像追加で進める承認、16:22 JSTに最終6画像の構成の承認を受領しました。[v1.1正式GitHub Release](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/tag/v1.1)は公開済みです。未ログインで取得したDEB・対応ソース・SHA256SUMSはチェックサム検証成功、配布原本とも一致しています。

| 提出項目 | 記録 |
| --- | --- |
| 更新PR | [CardputerZero/packages #1296](https://github.com/CardputerZero/packages/pull/1296) |
| 提出branch | `publish/zrterm-1.1-1796368992` |
| 提出head | `cd6ae8113ee8bdc3d562cf976ba471356b9f6fb1` |
| DEB upload先 | `nyasu3w2022-auto/packages` のbuffer Release `czdev-buffer` |
| 現在の状態 | 正式配信完了（2026-12-04 16:31 JST確認） |
| merge | MERGED：2026-12-04T07:27:55Z（16:27:55 JST） |
| merge SHA | `13ea3fbacfac5b97f89450c6fe84cc9c3962c924` |
| 公式validate | [run 47289302588](https://github.com/CardputerZero/packages/actions/runs/47289302588)：success |
| Update APT Index | [run 47289410313](https://github.com/CardputerZero/packages/actions/runs/47289410313)：success（16:31 JSTまでに完了） |

### 公開配信の照合（同日16:31 JST・未ログインcurl）

| 参照先 | 確認結果 |
| --- | --- |
| [Global registry](https://cardputerzero.github.io/generated/registry.json) | ZRTM／ZRTerm、version `1.1`、review `approved`、承認済み英語／日本語／簡体字中国語のdescription、最終6枚のscreenshots、下記DEB SHA-256に一致 |
| [中国向けregistry](https://cardputer-zero-repo.oss-cn-shenzhen.aliyuncs.com/packages/cn/registry.json) | Globalと同じ版・承認状態・承認済み3言語description・6画像・DEB SHA-256を確認 |
| [APT Packages](https://cardputerzero.github.io/packages/dists/stable/main/binary-arm64/Packages) | `Package: zrterm`、`Version: 1.1`、`Architecture: arm64`、`Size: 1892440`、下記SHA-256に完全一致 |
| [Globalカタログの実DEB](https://github.com/CardputerZero/packages/releases/download/apt-pool/zrterm_1.1_arm64.deb) | 未ログイン取得し、承認済み配布原本と`cmp`で完全一致 |
| [中国向けカタログの実DEB](https://cardputer-zero-repo.oss-cn-shenzhen.aliyuncs.com/packages/pool/main/zrterm/zrterm_1.1_arm64.deb) | 未ログイン取得し、承認済み配布原本と`cmp`で完全一致 |

両配信DEBはともに1,892,440 bytes、SHA-256 `c8de8f8260fd3900cf9f05a5da0d758f19cfc11a7da1fdded0a85cda4d755f73`です。公式6画像はすべてPNG・320×170で、承認済み原本とバイト一致しています。公式CI成功やmergeだけでなく、公開カタログ・APT・両地域の実配布物まで確認したため、ストア更新は正式配信完了とします。タグ・DEB・対応ソースは再生成しません。

### 提出までの試行履歴（同日・JST）

- **16:15頃：初回8画像の試行。** CLI事前検査が画像数上限6画像として拒否しました。**この試行ではupload・branch・PR作成はありませんでした。**
- **16:22：最終6画像のユーザー承認。** 日本語40×12とEscカウントダウンをOverview 80×25と1.1ヘルプへ置き換える構成で確定しました。
- **16:23：6画像で再実行。** 事前検査に成功し、buffer Release `nyasu3w2022-auto/packages` の `czdev-buffer` へのDEB uploadと上記branchのpushに成功しました。最後のPR作成APIは403となり、この時点ではPRは作成されませんでした。
- **16:27：PR作成成功。** 同じbranchからbrowserでPR #1296を作成しました。CI・merge・live配信はこの記録時点では未確認です。

bufferから未ログインでダウンロードしたDEBも、承認済み配布原本とバイト一致しています。容量・SHA-256は下表の固定DEBと同一です。upload・branch pushの成功とPR API 403を、初回8画像の事前検査拒否とは区別します。

初回提出[PR #1094](https://github.com/CardputerZero/packages/pull/1094)は2026-12-01にMERGEDとなり、公式mainのZRTermメタデータも公開済みです。今回の1.1は既存アプリの更新であり、1.0の初回審査待ちとは区別します。[1.0提出記録](store-submission-v1.0-ja.md)のopen・未merge表記は2026-11-29時点の履歴です。

## 承認済みの説明と最終6画像

承認済みの英語既定／日本語／簡体字中国語と最終6画像はリポジトリの`app-builder.json`へ反映済みで、PR #1296のmergeを経て両地域の公開registryへ正式配信済みです。掲載文はOverview 80×25／Compact 53×16／Large 40×12、Fn+I/Uの段階的な拡大縮小、Fn+Hヘルプ、AUTO／MANと手動移動・端ジャンプを現行仕様に合わせて簡潔に説明します。通常入力の長押しリピートとRogue右角の修正を含みますが、完全な端末互換性を保証しません。preview5から1.1への機能変更はありません。

2026-12-04 16:22 JSTに承認を受領した最終構成は以下の6画像で、画像参照は`app-builder.json`を正とします。1.0の6画像構成の日本語40×12とEscカウントダウンを、最後の2枚のOverview 80×25と1.1ヘルプへ置き換えました。

| 順序 | 画像パス | 内容 |
| --- | --- | --- |
| 1 | `screenshot/terminal-53x16.png` | Compact 53×16・AUTO |
| 2 | `screenshot/terminal-53x16-man.png` | Compact 53×16・MAN |
| 3 | `screenshot/terminal-40x12.png` | Large 40×12 |
| 4 | `screenshot/terminal-japanese-53x16.png` | 日本語53×16 |
| 5 | `screenshot/terminal-80x25.png` | Overview 80×25 |
| 6 | `screenshot/terminal-help.png` | ZRTerm 1.1のFn+Hヘルプ |

1.1ヘルプ画像は320×170のネイティブアプリ描画キャプチャで、実機写真ではありません。新しい動画の提出は今回不要です。初回提出の[英語字幕付き実機動画](https://github.com/CardputerZero/packages/pull/1094#issuecomment-7255424024)はpreview2撮影・GPS情報除去済みのまま保持します。1.1の新機能を撮影済みとは説明しません。追加資料は運営から具体的な依頼があった場合に対応します。

## 配布原本と実機確認の範囲

| 項目 | 値 |
| --- | --- |
| Release | [v1.1](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/tag/v1.1) |
| 固定タグのコミット | `c5f86c74975f9dfd65c26e6e606a4d8e09fd3585` |
| DEB | [`zrterm_1.1_arm64.deb`](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/download/v1.1/zrterm_1.1_arm64.deb) |
| DEB容量 | 1,892,440 bytes |
| DEB SHA-256 | `c8de8f8260fd3900cf9f05a5da0d758f19cfc11a7da1fdded0a85cda4d755f73` |
| 対応ソース | [`zrterm-1.1-src.tar.gz`](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/download/v1.1/zrterm-1.1-src.tar.gz) |
| ソース SHA-256 | `654d9e288075993dab766aa8711eef9e87df4cf6a1587a9af61ef3c3b72c8c60` |
| チェックサム | [SHA256SUMS](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/download/v1.1/SHA256SUMS) |

対応ソースの全217ファイルはv1.1タグのスナップショットと一致します。DEBと対応ソースを再生成せず、mainの後続文書・メタデータ更新は配布原本と区別します。DEB同梱文書のバイト照合はv1.1タグを基準とします。v1.0のタグ・Release・配布物も維持します。

1.1の実機受領はFn+Hの版表示とシェルの`a`長押しリピート／解放停止のみです。Rogue再確認は任意・未実施、Shift+Fn+WASDは今回未検査です。preview5の3モードでのキーリピート・Rogue右下角OK報告を1.1の全検証へ広げません。[1.1実機確認記録](device-confirmation-v1.1-ja.md)を参照してください。

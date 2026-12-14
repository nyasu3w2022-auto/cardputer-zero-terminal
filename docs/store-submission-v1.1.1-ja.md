# ZRTerm 1.1.1 — ストア更新記録

2026-12-14、実機確認報告に続き、ユーザーから正式リリースとストア更新の依頼を受領しました。既存ZRTM／ZRTermの1.1を1.1.1へ更新する提出です。

## 正式配信の完了

**ZRTerm 1.1.1のストア配信は完了しました。** 2026-12-14 11:43:56 JST、global／中国向けの両公開カタログで1.1.1とreview `approved`を確認しました。両カタログの実際のdownload URLから未ログイン取得したDEBはGitHub正式原本とバイト一致しました。掲載6画像、アイコン、3言語の説明、カテゴリ・権限も一致しました。

| 工程 | 結果 |
| --- | --- |
| [GitHub正式Release v1.1.1](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/tag/v1.1.1) | 公開済み。DEB・対応ソース・SHA256SUMSを未ログインで再取得して原本と照合済み。 |
| [ストア更新PR #1592](https://github.com/CardputerZero/packages/pull/1592) | 2026-12-14 11:38:21 JSTにMERGED。 |
| [公式Validate Package PR](https://github.com/CardputerZero/packages/actions/runs/49199717681) | 成功。公開パッケージのSHA-256も一致。 |
| [APT配布ワークフロー](https://github.com/CardputerZero/packages/actions/runs/49199788484) | 成功。merge SHA `f24213c522ac34205d4ea1248af542a451c5d36d`の配布処理。 |
| 両地域registry | ZRTM／ZRTerm 1.1.1、review `approved`。 |
| APT Packages | 1.1.1、arm64、容量・SHA-256が一致。 |

提出原本は`zrterm_1.1.1_arm64.deb`、1,913,670 bytesです。SHA-256は`44139156f6974c8ff2bbcc3105dee3be13b49e145d888cf09483b899c69ddf58`です。ソースアーカイブ内の全229ファイルがv1.1.1タグと一致しました。タグのcommitは`56035e7f22329cf5a74f8f2d06524549c7df0f84`です。公開後の本文追記はmain側だけに行い、タグとRelease資産は再生成していません。

## 掲載内容

既存の英語・日本語・簡体字中国語の説明と6画像構成を維持します。説明には、Ctrl入力・カーソル保存復元の互換修正と短い視覚BEL通知の1文を追加します。画面内ヘルプ画像だけは1.1.1の実アプリ描画へ更新します。新しい動画は作成しません。初回提出動画は旧preview撮影の記録として保持します。

| 順序 | 掲載画像 |
| --- | --- |
| 1 | Compact 53×16・AUTO |
| 2 | Compact 53×16・MAN |
| 3 | Large 40×12 |
| 4 | 日本語・53×16 |
| 5 | Overview 80×25 |
| 6 | 1.1.1キー操作ヘルプ |

共有コードZRTM、表示名ZRTerm、実行名・パッケージ名zrterm、権限申告、カテゴリ、アイコンは維持します。ヘルプ画像は320×170のネイティブ描画キャプチャで、実機写真ではありません。

## 配布と検証の基準

提出DEBはGitHub正式Releaseと同じ`zrterm_1.1.1_arm64.deb`です。原本の容量とSHA-256、対応ソース、タグはGitHub Releaseの`SHA256SUMS`で確認できます。既存1.1のGitHub配布資産は保持します。ストア側の旧版置換は、公式の更新・配信処理に従います。

実機報告の範囲は[1.1.1実機確認記録](device-confirmation-v1.1.1-ja.md)、導入と変更内容は[正式版の案内](release-1.1.1-ja.md)を参照してください。

## 提出経路

公式CLIのpreflight、contributor forkへのDEBアップロード、更新ブランチのpushは成功しました。PR APIだけが403になったため、再アップロードせず同じ`publish/zrterm-1.1.1-1797215786`ブランチからブラウザーでPRを作成しました。変更はmeta.json、1.1.1ヘルプ画像、新版manifestへの置換の3ファイルだけです。公式CIは成功しています。

中国向け公開URLの照合中に一時的なTLS接続失敗がありましたが、証明書検証を維持した再試行で取得・照合を完了しました。

## 公開カタログの参照先

- [global registry](https://cardputerzero.github.io/generated/registry.json)
- [中国向けregistry](https://cardputer-zero-repo.oss-cn-shenzhen.aliyuncs.com/packages/cn/registry.json)
- [APT Packages](https://cardputerzero.github.io/packages/dists/stable/main/binary-arm64/Packages)

公開カタログのdownload URLから取得したDEBを照合しました。global側APTメタデータを、APT実配信ミラーと取り違えないようにしてください。既存1.0・1.1のアプリGitHub Releaseには変更を加えていません。

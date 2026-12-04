# ZRTerm 1.1 — ストア更新記録

## 現在の状態：未提出・画像数調整中

2026-12-04、ユーザーが1.1の短い実機確認項目1・2を実施済み・OKと報告し、リリースを依頼しました。16:12 JSTに掲載文案と画像追加で進める承認を受領しました。[v1.1正式GitHub Release](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/tag/v1.1)は公開済みです。未ログインで取得したDEB・対応ソース・SHA256SUMSはチェックサム検証成功、配布原本とも一致しています。

ストアCLI事前検査は、承認済み8画像を画像数上限6画像として拒否しました。**upload・branch・PR作成は未実施で、ストア1.1更新は未提出です。** 現在は画像数ポリシーへの対応中で、最終画像構成は未確定です。PR URL・CI・merge・配信結果はありません。この記録はストア1.1公開成功の宣言ではありません。

初回提出[PR #1094](https://github.com/CardputerZero/packages/pull/1094)は2026-12-01にMERGEDとなり、公式mainのZRTermメタデータも公開済みです。今回の1.1は既存アプリの更新であり、1.0の初回審査待ちとは区別します。[1.0提出記録](store-submission-v1.0-ja.md)のopen・未merge表記は2026-11-29時点の履歴です。

## 更新する説明と画像

承認済みの8画像・英語既定／日本語／簡体字中国語の文案はローカル`app-builder.json`へ反映済みですが、まだストアへ送信していません。掲載文はOverview 80×25／Compact 53×16／Large 40×12、Fn+I/Uの段階的な拡大縮小、Fn+Hヘルプ、AUTO／MANと手動移動・端ジャンプを現行仕様に合わせて簡潔に説明します。通常入力の長押しリピートとRogue右角の修正を含みますが、完全な端末互換性を保証しません。preview5から1.1への機能変更はありません。最終画像構成を調整後、掲載画像の参照は`app-builder.json`を正とします。1.1ヘルプ画像は320×170のネイティブアプリ描画キャプチャで、実機写真ではありません。

新しい動画の提出は今回不要です。初回提出の[英語字幕付き実機動画](https://github.com/CardputerZero/packages/pull/1094#issuecomment-7255424024)はpreview2撮影・GPS情報除去済みのまま保持します。1.1の新機能を撮影済みとは説明しません。追加資料は運営から具体的な依頼があった場合に対応します。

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

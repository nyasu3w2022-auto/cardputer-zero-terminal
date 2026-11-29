# ZRTerm 1.0 ストア提出記録

確認日：2026-11-29 20:55 JST。記録作成：Manus AI。

## 提出結果

正式版 `zrterm_1.0_arm64.deb` を、[公式ストア提出PR #1094](https://github.com/CardputerZero/packages/pull/1094) として提出しました。英語・日本語・簡体字中国語の掲載情報、アイコン、6枚の画像を含みます。名前はZRTerm、パッケージ名は`zrterm`、共有コードは`ZRTM`です。

PRはopen・未マージです。新規アプリの初回提出では自動マージされないため、運営による動画・内容の確認と手動マージを待っています。**ストア掲載完了を意味しません。共有コードの確保・掲載確定も未確認です。**

## 公式の自動チェック

以下の2件は両方とも成功しました。

- [Validate Package PR / validate](https://github.com/CardputerZero/packages/actions/runs/46259379060/job/141335293813)
- [Capture Submission to Staging / capture](https://github.com/CardputerZero/packages/actions/runs/46259377154/job/141335290883)

[公式検証ボットのコメント](https://github.com/CardputerZero/packages/pull/1094#issuecomment-7255414401)にも、全自動チェック通過と、初回提出の実機動画・手動審査の必要性が記録されています。

## 実機動画

採用済みの英語字幕付き動画を、[PRの動画コメント](https://github.com/CardputerZero/packages/pull/1094#issuecomment-7255424024)へ添付しました。コメントには操作説明とチャプター時刻を付けています。

撮影時の版はpreview2で、正式1.0と端末機能は同一です。正式1.0 DEBについて別途受領した「実機確認完了・問題なし」の報告とは区別しています。Fn+Escや途中でEscを離す操作が、この動画で実演されているとは説明していません。

[添付動画](https://github.com/user-attachments/assets/f4504066-b51f-484f-a7b6-0d6e72f03d0a)を未ログインで取得し、位置情報を除去した採用原本とのバイト一致を確認しました。元映像の切り詰め、切り抜き、再拡縮、速度変更は行っていません。

- ファイル：`zrterm-preview2-demo-subtitled-en.mp4`
- 容量：8,689,348 bytes
- SHA-256：`819c33de32d062b3ccd34265a01afe83d55697d98a4d3928e2ae65e52cf71e42`

## 提出パッケージと正式版の保全

公式CIが[stagingへコピーしたDEB](https://github.com/CardputerZero/packages/releases/download/staging/zrterm_1.0_arm64.deb)を未ログインで取得し、正式配布原本とのバイト一致を確認しました。stagingは審査用で、正式ストア掲載先ではありません。

- 容量：1,823,842 bytes
- SHA-256：`69083df8b613122f39cf3bdcff6ad11ac7076f8d57c3ea512a803d7a0980e591`
- 提出ブランチ：`nyasu3w2022-auto:publish/zrterm-1.0-1795952064`
- 提出コミット：`d83ac7c68e135e9ae47b616d7dca3aa7f75a2d04`

今回の提出および状況文書の更新では、[v1.0タグ](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/tree/v1.0)、DEB、対応ソースアーカイブを変更していません。タグのソースコミットは`13576200e1c57b65e41434e1d632d4c146a03292`です。[正式GitHub Release](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/tag/v1.0)から引き続き取得できます。

準備時点の提出案、承認前チェック、ビルド時のログは当時の記録として残し、現在の提出状態は本書とREADMEに記載します。

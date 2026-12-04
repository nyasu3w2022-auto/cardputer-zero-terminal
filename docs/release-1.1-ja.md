# 1.1 — 正式公開版の導入・確認

2026-12-04、mainへの反映を完了し、[v1.1正式Release](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/tag/v1.1)を公開しました。**preview5から機能変更はなく、版番号と配布文書の整備のみ**です。3表示モード、キーリピート修正、Rogue右角修正、端ジャンプ、10行ヘルプ等を維持します。ストア更新は未提出（画像数調整中）です。最新の状態は[1.1ストア更新記録](store-submission-v1.1-ja.md)を参照してください。

## 導入

GitHub Releaseから[ARM64 DEB `zrterm_1.1_arm64.deb`](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/download/v1.1/zrterm_1.1_arm64.deb)、[対応ソース](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/download/v1.1/zrterm-1.1-src.tar.gz)、[SHA256SUMS](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/download/v1.1/SHA256SUMS)を取得できます。ダウンロード先で`sha256sum -c SHA256SUMS`を実行し、DEBを実機へ転送してください。ZRTermと他のfbdevアプリを終了してから更新します。

```sh
sudo apt install ./zrterm_1.1_arm64.deb
zrterm
```

実行は画面・入力の権限を持つ一般ユーザーで行い、`sudo zrterm`は使いません。

## 1.1の短い実機確認 — 2026-12-04受領済み

ユーザーから16:00 JSTに「確認の1,2を実施しました。OKです。3はオプションのようなので実施していません。」との報告を受領しました。

1. **実施済み・OK：** Fn+Hでヘルプを開き、版表示が**ZRTerm 1.1**であることを確認。
2. **実施済み・OK：** ヘルプを閉じたシェルで`a`を長押しすると`aaaa…`とリピートし、離すと停止することを確認（Enter不要）。
3. **任意・未実施：** Rogue右下角の1.1での再確認。preview5の既存OK報告を保持します。後日再確認する場合は同一ゲーム内で比較し、セーブ原本を守ってください。

今回の1.1実機受領範囲は項目1・2だけです。preview5の3モードでの`a`／`b`／`c`・Sym+T/G等とRogue右下角の報告は別の記録として保持し、1.1で同じ全項目を再検証したとはしません。Shift+Fn+WASDは今回未検査で、全キー・全機能・性能・長期安定性の保証ではありません。詳細は[1.1実機確認記録](device-confirmation-v1.1-ja.md)と[preview5実機確認記録](device-confirmation-v1.1~preview5-ja.md)を参照してください。

## 配布物と記録の基準

DEBは1,892,440 bytes、SHA-256は`c8de8f8260fd3900cf9f05a5da0d758f19cfc11a7da1fdded0a85cda4d755f73`です。対応ソースのSHA-256は`654d9e288075993dab766aa8711eef9e87df4cf6a1587a9af61ef3c3b72c8c60`、全217ファイルはv1.1タグ（`c5f86c74975f9dfd65c26e6e606a4d8e09fd3585`）と一致します。配布原本は再生成しません。DEB同梱文書のバイト照合はv1.1タグを基準とし、mainの公開後の文書・メタデータ更新とは区別します。[版付き検証ログ](test-logs/identity-v1.1.log)は生成時点の記録です。

既存[v1.0 Release](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/tag/v1.0)のDEB・対応ソース・タグは維持します。版数は[識別名・版数](identity-ja.md)、変更履歴は[リリースノート](release-notes-ja.md)を参照してください。

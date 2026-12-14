# ZRTerm 1.1.1 — 正式版の導入・変更内容

ZRTerm 1.1.1はCtrl入力と端末の保存・復元を修正し、BELの視覚通知を追加する正式版です。ユーザーが実機確認した1.1.1~preview2から機能は変えず、版番号と配布資料を整えたものです。

## 導入

[GitHub Release v1.1.1](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/tag/v1.1.1)から[ARM64 DEB](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/download/v1.1.1/zrterm_1.1.1_arm64.deb)、[対応ソース](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/download/v1.1.1/zrterm-1.1.1-src.tar.gz)、[SHA256SUMS](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/download/v1.1.1/SHA256SUMS)を取得できます。

```sh
sha256sum -c SHA256SUMS
# ZRTermと他の画面使用アプリを終了してから：
sudo apt install ./zrterm_1.1.1_arm64.deb
zrterm
```

画面・入力への権限を持つ一般ユーザーで起動します。`sudo zrterm`は使いません。Debianの版順は`1.1 < 1.1.1~preview2 < 1.1.1`です。

## 1.1からの変更

| 対象 | 変更 |
| --- | --- |
| Ctrl+文字 | Ctrl+I/J/Mを従来のHT/LF/CRへ変換します。大小英字・Ctrl記号・数字の従来別名とNUL、Alt併用も扱います。 |
| `CSI s/u` | カーソル保存・復元を実装します。DECLRMM有効時の`CSI s`は従来の左右マージン設定です。 |
| `ESC 7/8` | 位置・文字属性に加え、文字集合指定・選択を保存・復元します。 |
| RIS `ESC c` | 反転解除とprimary画面への初期化を同期します。保存スロットも初期化します。 |
| CPR `CSI 6n` | DECOM有効時は領域相対の位置を返します。通常モードの応答は維持します。 |
| BEL | ステータス右端に白い小枠を約120ms表示します。音は鳴らさず、端末内容とAUTO／MANの色は変えません。 |

固定80×25、3表示モード、Fn操作、キーリピート、Sym、フォント補完、Esc長押しは維持します。行の倍率表示、mouse、copy/paste、scrollback、設定保存は追加しません。端末機能の一般的な修正であり、外部IME専用の置換処理はありません。詳細は[Ctrl修正](keyboard-compat-preview1-ja.md)と[制御列修正](vt100-compat-preview2-ja.md)を参照してください。

## 確認記録

2026-12-14、ユーザーからBEL・横罫線・画面反転と復帰・cp0-imeの動作に問題がないとの実機報告を受領しました。報告対象はpreview2です。[実機確認記録](device-confirmation-v1.1.1-ja.md)に範囲を記録しています。

正式版ではLinuxとARM64を再ビルドしました。CTestの全11ターゲット、SDL統合45項目、日本語描画61項目、パッケージ識別13項目が成功しました。画面内ヘルプの1.1.1表示と掲載6画像の規格も確認しました。版付き検査の結果は[1.1.1の検査ログ](test-logs/identity-v1.1.1.log)、ストアの状態は[ストア更新記録](store-submission-v1.1.1-ja.md)を参照してください。

既存1.0・1.1のGitHubタグとRelease資産は変更・再生成しません。1.1.1のDEBと対応ソースはv1.1.1タグのスナップショットで固定します。公開後のストア進行状況の追記は、配布原本とは区別します。

ストア更新も正式配信まで完了しました（2026-12-14 11:43:56 JST確認）。[更新PR #1592](https://github.com/CardputerZero/packages/pull/1592)は公式検査成功後にmerge済みです。両地域の配布DEB、掲載画像、カタログ、APTは原本と照合済みです。

# 1.1.1 — 正式公開版

ZRTerm 1.1.1は、採用された1.1.1~preview2のCtrl入力・保存復元・RIS・CPR修正と視覚BELを含む正式版です。2026-12-14、ユーザーからBEL、横罫線、画面反転と復帰、cp0-imeの実機動作OKと正式公開・ストア更新の依頼を受領しました。preview2から機能変更はありません。

CMake、`APP_RELEASE_VERSION`既定値、app-builderの版番号は`1.1.1`です。Debian revisionは空、DEBは`zrterm_1.1.1_arm64.deb`、CLI／画面内ヘルプはZRTerm 1.1.1です。表示名ZRTerm、実行名・Debian名zrterm、共有コードZRTMを維持します。

[正式版の案内](release-1.1.1-ja.md)、[実機確認記録](device-confirmation-v1.1.1-ja.md)、[ストア更新記録](store-submission-v1.1.1-ja.md)、[版付き検査ログ](test-logs/identity-v1.1.1.log)を参照してください。旧正式1.0・1.1のGitHubタグと配布原本は保持します。以下は旧版の履歴です。

---

# 1.1 — 正式公開版

2026-12-04、ユーザーの実機確認・公開承認を受けてmainへ反映し、[v1.1正式Release](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/tag/v1.1)を公開しました。**preview5から機能変更はなく、版番号と配布文書の整備のみ**です。1.0からはOverview 80×25、段階的なFn+I/U、Fn+Hヘルプ、Shift+Fn+WASDの端ジャンプ、通常入力の長押しリピート修正、Rogue右角のREP折返し修正を追加・更新しています。既存Compact 53×16／Large 40×12、固定80×25のPTY、AUTO／MANとEscの動作は維持します。

同日16:00 JST、1.1の確認項目1（Fn+Hの版表示）・2（シェルの`a`長押しリピートと解放停止）は実施済み・OKと受領しました。項目3のRogue再確認は任意・未実施です。16:12 JSTに文案と画像追加、16:22 JSTに最終6画像の構成の承認を受領しました。[1.1実機確認記録](device-confirmation-v1.1-ja.md)を参照してください。preview5の3モードでの`a`／`b`／`c`・Sym+T/G等とRogue右下角の既存OK報告は[preview5記録](device-confirmation-v1.1~preview5-ja.md)として保持し、1.1の全モード・全キー確認へ広げません。Fn操作原文「Fn+I/O,H」をFn+Uの個別確認へ読み替えず、Shift+Fn+WASDは今回未検査です。

CMakeの数値版、`APP_RELEASE_VERSION`既定値、app-builderの`version`は`1.1`、Debian revisionは空です。[正式ARM64 DEB](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/download/v1.1/zrterm_1.1_arm64.deb)、[対応ソース](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/download/v1.1/zrterm-1.1-src.tar.gz)、[SHA256SUMS](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/download/v1.1/SHA256SUMS)を公開済みです。DEBは1,892,440 bytes、SHA-256は`c8de8f8260fd3900cf9f05a5da0d758f19cfc11a7da1fdded0a85cda4d755f73`、ソースのSHA-256は`654d9e288075993dab766aa8711eef9e87df4cf6a1587a9af61ef3c3b72c8c60`です。ソース全217ファイルはv1.1タグ（`c5f86c74975f9dfd65c26e6e606a4d8e09fd3585`）と一致し、未ログイン取得した3資産もチェックサム検証・原本一致を確認済みです。配布原本は再生成せず、DEB同梱文書のバイト照合はv1.1タグを基準とします。mainの後続文書・メタデータ更新と配布時点の記録を区別してください。[版付き検証ログ](test-logs/identity-v1.1.log)と[導入・確認](release-1.1-ja.md)も参照してください。

**1.1のストア更新は正式配信完了です（同日16:31 JST確認）。[PR #1296](https://github.com/CardputerZero/packages/pull/1296)は公式validate成功後16:27:55 JSTにMERGEDとなり、Update APT Indexも成功しました。** 両地域の公開registryで1.1・review `approved`・承認済み3言語の説明と6画像、APTで版・容量・SHA-256の一致を確認済みです。両カタログの実download URLから未ログイン取得したDEBは承認原本と完全一致し、公式6画像も320×170 PNG・原本バイト一致です。初回8画像の試行は上限6画像のCLI事前検査で拒否され、その試行ではupload・branch・PR作成はありませんでした。承認済みの最終6画像と英語／日本語／簡体字中国語は`app-builder.json`へ反映済みです。6画像での再実行は事前検査・bufferへのDEB upload・branch pushに成功し、最後のPR API 403の後、同じbranchからbrowserでPRを作成しました。bufferから未ログイン取得したDEBも承認原本とバイト一致しています。参照URL・merge SHA・照合結果は[1.1ストア更新記録](store-submission-v1.1-ja.md)を参照してください。1.1ヘルプ画像はネイティブアプリ描画キャプチャで、実機写真ではありません。新しい動画は今回不要で、初回動画はpreview2撮影のまま保持します。1.0の初回ストア提出PR #1094は2026-12-01にMERGED、公式mainのZRTermメタデータも公開済みです。正式1.0の配布物・タグ・Releaseは維持します。以下のpreview5以前の節は未確認・未merge表記を含め当時の履歴として保持し、現在はこの1.1節と新しい記録を優先してください。

---

# 1.1~preview5 — 通常入力の長押しリピートを修正（開発版）

現在の開発版は`1.1~preview5`です。ユーザーから通常入力でキーリピートが働かず、シェルで`a`を押し続けても`a`が1つだけ入力されるとの具体的な報告を受領しました。preview5は通常のテキスト入力、Backspace、端末カーソルキー、キーパッド、Sym入力をタイマー補完の対象にし、解放時に停止します。カーネルイベントとアプリ側タイマーでは押下ごとに一方だけを使い、二重リピートを避けます。

これはOSドライバーが原因だと測定・特定したものではなく、実機の生イベントは収集していません。修飾キーとFn+I/U/Q/H、Shift+Fn+WASDはリピートしません。Escの初回送信・1秒後のバー・3秒長押し終了を維持し、通常のタイマーリピートには含めません。ヘルプ中の入力抑制とキー解放までの隔離も維持します。[preview5キーリピートガイド](key-repeat-preview5-ja.md)を参照してください。**preview5の実機確認は未確認です。**

preview4で修正されたRogue右角の症状は引き続き解消状態を維持する対象です。ユーザーからは2026-12-03に当該症状の解消を実機確認したとの報告を受領しています。これはRogueの当該症状に限り、全ガイド項目・全サイズの確認を意味しません。[preview4実機確認記録](device-confirmation-v1.1~preview4-ja.md)。

CMakeの数値版は`1.1`、`APP_RELEASE_VERSION`既定値とapp-builderの`version`は`1.1~preview5`、Debian revisionは空です。[ARM64 DEB出力先](../dist/zrterm_1.1~preview5_arm64.deb)はGit管理外のローカル`dist/`のため、開発タスクの添付を使います。ビルド・検証記録の保存先は[test-logs/identity-v1.1~preview5.log](test-logs/identity-v1.1~preview5.log)です。追加テスト、パッケージの検査結果・容量・SHAは実際の生成・検証後のログに従い、未確認値は記しません。

開発ブランチは`feature/help-overview-1.1-preview1`、正式版は`1.0`のままです。mainへの反映、新規GitHub Release・ストア更新は対象外で、正式タグ・DEB・対応ソース・提出PR #1094は変更しません。

**以下のpreview4以前の節は当時の本文・版数・確認状態を保持します。** キーリピートについてのpreview4の「対象キー等が未特定」は当時の記録です。最新の内容は本preview5節と[preview5実機確認ガイド](key-repeat-preview5-ja.md)を参照してください。

---

# 1.1~preview4 — Rogue右端の早すぎるREP折返しを修正（開発版）

現在の開発版は`1.1~preview4`です。**ホストで原因を再現・局所修正を確認しました。** 2026-12-03、ユーザーから「問題解消を確認しました。」との実機報告を受領しました。対象はRogueの右端の字形が左端へ出る症状の解消確認に限り、確認ガイドの全項目・全サイズの独立確認ではありません。キーリピートについては別の報告事項として対象キー等が未特定で、意図・原因・修正の有無は未確認です。[preview4実機確認記録](device-confirmation-v1.1~preview4-ja.md)を参照してください。preview3ガイド案内後の「その他の確認項目はOKでした。」との報告は[preview3実機確認記録](device-confirmation-v1.1~preview3-ja.md)に記載し、preview4報告と混同しません。Rogueの右角問題はpreview3では未修正で、同じCardputerへSSH接続した場合は正常とのユーザー報告も受領しました。

ユーザー提供セーブのコピーを未改変の`bsdgames-nonfree 2.17-9build1`で復元しました。PTY80×25・`TERM=xterm-256color`の実出力にCSI REP後の最後のリテラル`-`があり、80列目で終わる並びでした。私的領域での実出力再生で修正前の症状を再現し、修正後は参照tmuxと80×25の全2,000セルが一致、入力分割を変えても同じ画面でした。セーブ原本は変更・公開せず、マップ本文・実出力バイト列・非公開キャプチャのパスも収録しません。このホスト照合を実機の成功とは扱いません。

- 公開可能な最小合成再現は`ESC[2J ESC[12;65H '-' ESC[14b '-'`です。修正前は12行65〜79列の15個の`-`の後、80列目を空白のまま最後の`-`が13行1列目へ出ます。tmux 3.4／XTerm 390と修正後は12行65〜80列の16個です（行・列は1始まり）。
- vendored libvterm 0.3.3の`src/state.c`でREP後の`pos.col`はすでに次セルを指しているため、遅延折返し判定の幅の再加算を除き、条件を`if (state->pos.col >= row_width)`とします。理由をコメントで残し、既存のREPを行内に制限する方針は維持します。RogueやPTYバイト列は改変せず、REP全体を再設計しません。
- ホストのコア回帰は修正前26件中23成功・3失敗、修正後26/26成功です。証明範囲はこの早すぎる折返しで、一般的な全角REPや完全な端末適合性は認証しません。追加スイート・パッケージの結果は実行後の版付きログを参照し、未実施の成功件数・容量・SHAは記載しません。
- Shift+Fn+WASDの端ジャンプ、版番号込み10行のヘルプ、Overview 80×25／Compact 53×16／Large 40×12、PTY固定80×25、通常折返し・AUTO／MAN・Escは維持します。無関係な広範囲の修正は含めません。

CMakeの数値版は`1.1`、`APP_RELEASE_VERSION`の既定値とapp-builderの`version`は`1.1~preview4`、revisionは空です。[ARM64 DEB出力先](../dist/zrterm_1.1~preview4_arm64.deb)はGit管理外のローカル`dist/`で、配布は開発タスクのDEB添付を使います。ビルド・検証の記録先は[test-logs/identity-v1.1~preview4.log](test-logs/identity-v1.1~preview4.log)です。同じセーブ原本を先にバックアップし、作業用コピーを実機で復元する[preview4の確認ガイド](rogue-wrap-preview4-ja.md)を参照してください。Rogueが復元時にセーブを消費する場合があるため、原本を直接渡しません。

開発ブランチは`feature/help-overview-1.1-preview1`、正式版は`1.0`のままです。mainへの反映、新規GitHub Release・ストア更新は対象外で、正式タグ・DEB・対応ソース・Release・提出PR #1094は変更しません。旧previewの成果物・ガイド・ログも維持します。

**以下のpreview3以前の節は当時の本文・ハッシュをそのまま保持しています。** preview3の「未確認」は作成時点の状態で、2026-12-03の受領報告は[preview3実機確認記録](device-confirmation-v1.1~preview3-ja.md)を参照してください。後続の修正・preview4実機報告は上記preview4の節と[preview4実機確認記録](device-confirmation-v1.1~preview4-ja.md)を参照してください。

---

# 1.1~preview3 — 描画問題の診断用に端ジャンプを先行追加（開発版）

現在の開発版は`1.1~preview3`です。2026-12-03、ユーザーから[preview2ガイド](help-overview-preview2-ja.md)の番号付きチェック1・2・3・4はすべてOKとの実機報告を受領しました。対象範囲は[preview2実機確認記録](device-confirmation-v1.1~preview2-ja.md)のとおりで、全キー・性能・長期安定性の保証ではありません。**preview3の実機確認は未確認**です。

同時に、以前から続く「本来右端に表示されるはずの字形が、ときどき左端に現れる」症状が報告されました。Overview 80×25によって明確になったとのことです。**UNRESOLVED（未解決）、原因は不明です。** 行折返しが原因だとは断定しません。ユーザーの依頼どおり、まずShift+Fn+WASDを追加して診断を助け、今回の行折返し修正は行いません。端ジャンプの追加はこの問題の修正ではなく、現行previewが全面的に問題なしという意味でもありません。

- Compact 53×16／Large 40×12で、Shift+Fn+Wは`y=0`・`x`維持、Aは`x=0`・`y`維持、Sは`y=25-viewportrows`・`x`維持、Dは`x=80-viewportcols`・`y`維持です。表示窓だけを端へ移動し、子端末のカーソルは動かしません。
- Compact／Largeでは、すでに対応する端にいて座標が変わらない場合もMANになります。Overviewでは4方向すべてno-opで、AUTO／MANも変えません。
- 端ジャンプは押下時のみで長押しリピートしません。通常のFn+WASDは従来どおり1セルパンと長押しリピートを維持します。ヘルプ中は端ジャンプも抑制します。
- Fn+Hに`Shift+Fn+WASD  Jump to edge`を追加し、ヘルプは版番号込み10行、版番号以外はキー割当だけです。削除済みの仕様説明2行は復活させません。全モード共通8×13 BDF・英語ラベル、表示サイズ・PTY固定80×25、Escの既存動作は維持します。

CMakeの数値版は`1.1`、`APP_RELEASE_VERSION`の既定値とapp-builderの`version`は`1.1~preview3`、revisionは空です。試用パッケージの出力先は[`dist/zrterm_1.1~preview3_arm64.deb`](../dist/zrterm_1.1~preview3_arm64.deb)、ビルド・検証の記録先は[test-logs/identity-v1.1~preview3.log](test-logs/identity-v1.1~preview3.log)です。この文書で新しい成功件数・容量・SHAを断定せず、旧版の値を流用しません。現行の確認依頼は[preview3の端ジャンプガイド](edge-jump-preview3-ja.md)、ビルド例は[README](../README.md)を参照してください。

開発ブランチは引き続き`feature/help-overview-1.1-preview1`、正式版は`1.0`です。mainへの反映、新規GitHub Release・ストア更新は対象外で、正式配布物・提出PR #1094は変更しません。設定・表示サイズの永続保存、角への専用キー割当も今回の対象外です。

**以下のpreview2以前の節は当時の履歴として本文を維持しています。** preview2の「未確認・未受領」は作成時点の状態です。2026-12-03の受領報告は[新しい実機確認記録](device-confirmation-v1.1~preview2-ja.md)を参照してください。既存previewガイドは変更しません。

---

# 1.1~preview2 — ヘルプの非キー割当2行を削除（開発版）

現在の開発版は`1.1~preview2`です。Fn+Hのヘルプから`80x25 / 53x16 / 40x12`と`Bar at 1s; release cancels exit`の2行だけを削除し、版番号を含む9行、版番号以外はキー割当だけにしました。Escの1秒後のバー・3秒長押し終了・途中releaseでの取消、表示サイズ・入力動作は変更しません。

CMakeの数値版は`1.1`のまま、`APP_RELEASE_VERSION`の既定値とapp-builderの`version`は`1.1~preview2`です。試用DEBは[`dist/zrterm_1.1~preview2_arm64.deb`](../dist/zrterm_1.1~preview2_arm64.deb)、実測検証の記録先は[test-logs/identity-v1.1~preview2.log](test-logs/identity-v1.1~preview2.log)です。新しい件数・容量・SHAはこの文書では断定せず、旧版の値を流用しません。

ユーザーは従来のヘルプを閲覧済みですが、**preview2の実機確認は未確認で、全項目の実機受け入れ報告も未受領**です。[preview2の変更内容・確認手順](help-overview-preview2-ja.md)を参照してください。開発ブランチは引き続き`feature/help-overview-1.1-preview1`、正式版は`1.0`です。mainへの反映、新規GitHub Release・ストア更新は対象外で、正式配布物・提出PR #1094は変更しません。

**以下のpreview1以前の節は当時の履歴として本文を維持しています。**

---

# 1.1~preview1 — ローカルヘルプと80×25 Overview（開発版）

正式版は引き続き1.0です。この開発版は`feature/help-overview-1.1-preview1`で扱い、mainへの反映、新規GitHub Release、ストア更新は対象外です。v1.0タグ（参照コミット`13576200e1c57b65e41434e1d632d4c146a03292`）、正式DEBと対応ソース、提出PR #1094は変更しません。**preview1の実機確認は未実施**です。1.0の実機確認報告を新機能の確認として流用しません。

- Fn+Hでビルド版番号とキー操作を示すローカルヘルプを開閉します。全表示モードで8×13 BDFの英語ラベルを使い、システム日本語フォントに依存しません。子端末にヘルプ文字列を流しません。
- ヘルプ中の修飾キーなしEscは、子端末へ送らずにヘルプを閉じます。同じ押下を続けると1秒でカウントダウン、3秒で終了し、途中で離せば終了だけを取り消します。Fn+Escはヘルプ中も即時終了です。通常画面の最初のEsc送信と長押し終了は維持します。
- ヘルプ中は通常キーやパン・サイズ切替等を抑制しますが、PTYのポーリング・出力取り込みは継続します。
- Fn+IはOverview 80×25 → Compact 53×16 → Large 40×12の順に文字を拡大し、Fn+Uは逆順に縮小します。1押下につき1段階で長押しリピートせず、端で止まって循環しません。毎回の標準起動は53×16です。
- Overviewは4×6 BDFの320×150 px本文、10 pxの空き、y=160…169の6×10ステータス行です。全体把握用の小さい表示で、細字の可読性は保証しません。既存53×16／40×12の描画寸法は変更しません。
- Overview中のFn+W/A/S/Dは無効でAUTO／MANを変えません。MANのまま抜けると進入前の表示位置へ新しい表示範囲内で復帰し、AUTOなら通常のカーソル追従に戻ります。PTYは全モードで固定80×25です。
- 試験・明示起動用の`--overview`と`--show-help`を追加し、`--large`を維持します。通常のSym、Ctrl+C、Shift+Space、Fn+F/Z/X/CとFn+O/P（F11／F12）は変更しません。

CMakeの数値版は`1.1`、`APP_RELEASE_VERSION`の既定値は`1.1~preview1`です。Debianの`~`は正式`1.1`より前に並びます。revisionなしの試用DEBは[`dist/zrterm_1.1~preview1_arm64.deb`](../dist/zrterm_1.1~preview1_arm64.deb)で、正式配布物は上書きしません。現在のビルド例は[README](../README.md)、変更範囲・実機受け入れは[専用手順](help-overview-preview1-ja.md)を参照してください。実測結果・容量・SHAは今回の検証記録に記載し、過去の成功件数を流用しません。

Shift+Fnによる端・角ジャンプ、設定・表示サイズの永続保存、角への専用キー割当は未実装です。後二者は今後の判断事項で、今回の実装には含めません。

**以下の1.0以前の節は当時の履歴として本文を維持しています。** PRのopen／未merge・CI等も2026-11-29時点の記録であり、この開発作業で現在のライブ状態は再照会していません。正式1.0の実機確認は[既存記録](device-confirmation-v1.0-ja.md)の対象だけです。

---

# 1.0 — 採用済み実装の正式版

2026-11-29、現行実装の正式版番号を`1.0`とする判断を受領しました。機能は採用済みの`0.1.7-preview2`と同じで、変更は版番号・配布文書・ライセンス通知です。CMakeの`PROJECT_VERSION`と`app-builder.json`の`version`を`1.0`に揃え、DEBのrevision接尾辞を空にして、正式ファイル名を`dist/zrterm_1.0_arm64.deb`としました。版文字列以外の実行時ソースと既存アセットはpreview2から不変です。

同日、GitHub保守の依頼に基づき、対応ソースをcommit／pushして公開中の[v1.0 Release](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/tag/v1.0)を登録しました。DEB、対応ソース、`SHA256SUMS`を添付済みです。配布ソースの全195ファイルはv1.0タグと一致します。mainの後続文書整理は配布原本へ反映せず、同梱文書と版付きログは生成時点の記録として保持しています。

preview2では、53×16・40×12の両方で短いEscの通常動作、約1秒保持でのバー表示と途中releaseによる取消、約3秒保持での終了を確認し、Fn+QとFn+WASDを含む通常利用にも不具合は報告されていません。これとは別に、正式版`zrterm_1.0_arm64.deb`について、ユーザーから1.0の実機確認完了・問題なしとの報告を受領しました。詳細は[1.0実機確認記録](device-confirmation-v1.0-ja.md)を参照してください。この報告はFn+Escの個別確認、全キー・性能・長期安定性の検証を意味しません。

英語字幕付き実機動画`zrterm-preview2-demo-subtitled-en.mp4`はユーザー採用済みです。撮影時の版はpreview2で、1.0は同じ機能です。GPS情報除去済みの動画を2026-11-29に[提出PRコメント](https://github.com/CardputerZero/packages/pull/1094#issuecomment-7255424024)へ投稿し、preview2撮影・1.0と機能同一であることを明記しています。

1.0のビルドと検証結果は[test-logs/identity-v1.0.log](test-logs/identity-v1.0.log)へ新規保存しました。Linux／ARM64ビルド、CTest6/6、SDL／実PTY29/29、日本語描画61/61、パッケージ検査13/13が成功しています。過去のログを1.0の検証結果として流用していません。正式DEBは1,823,842 byte、SHA-256 `69083df8b613122f39cf3bdcff6ad11ac7076f8d57c3ea512a803d7a0980e591`です。配布DEB・ソース・v1.0タグは不変です。

preview1・preview2・旧v0.1.6の成果物は固定保存し、過去のログと以下のpreview2履歴も維持します。旧Releaseの23添付資産は公開対象から除外し、旧Releaseのタイトル・説明・タグ・Git履歴は履歴として保持しています。旧Phosphorの全文通知は[旧フォント通知](historical-font-notice-ja.md)として追補済みです。

2026-11-29、正式ストア提出[PR #1094](https://github.com/CardputerZero/packages/pull/1094)を作成しました。PRはopen・未mergeです。公式CIの`Capture Submission to Staging/capture`と`Validate Package PR/validate`は両方successで、公式stagingへコピーされたDEBのSHA-256は上記の配布原本と一致します。新規アプリの初回提出なので自動mergeされず、運営の実機動画・内容確認と手動merge待ちです。ストア掲載完了ではなく、共有コード`ZRTM`も提出済みですが掲載・確保確定ではありません。詳細は[1.0ストア提出記録](store-submission-v1.0-ja.md)を参照してください。

## 0.1.7-preview2 — Esc長押し終了・掲載文改訂のローカル確認版（履歴）

修飾キーなしでEscを押すと、最初のEscは直ちに子端末へ送信します。そのまま1秒押し続けると残り時間とプログレスバーのオーバーレイを表示し、押下開始から3秒でアプリを終了します。バーは表示開始時に満量で、残り2秒に合わせて減ります。途中で離すと終了を取り消し、元の端末画面へ戻ります。Fn+Escによる即時終了は維持します。Ctrl/Alt/Shift付きEscでは開始せず、途中の修飾キー押下、入力リセット・同期喪失、SDLのフォーカス喪失では取り消します。Escの自動リピートで端末へ連続送信しません。

53×16／40×12、仮想80×25、AUTO／MANの状態色、Sym、HOME起動、Shift+Space、欠字だけを既存システムフォントで補う表示方式は維持します。掲載文は英語・日本語・簡体字中国語でAUTOのカーソル追従とMANの手動スクロールを続けて説明し、Rogueがある程度遊べる旨と任意の`sudo apt install bsdgames-nonfree`を補足しました。Rogueは同梱・必須依存にしません。

導入ファイルは`zrterm_0.1.7-preview2_arm64.deb`です。preview1は実機確認済みの原本としてバイト列を維持し、上書きしません。2026-11-29、ユーザーからpreview2の修飾キーなしEscについて、短押しでは通常動作し、約1秒保持でバーが現れ、離すと終了せず、約3秒保持で終了するとの実機報告を受領しました。53×16と40×12の両方で同様に確認され、Fn+QとFn+WASDを含む通常利用も前後とも不具合なしとの報告です。Fn+Escは今回特に報告されていません。全キー検証、性能・長期安定性ベンチマークを行った意味ではありません。preview2の準備時点では公開・提出、push、タグ・Release作成、旧Release資産の変更は行っていません。ビルドと検証結果は[test-logs/identity-v0.1.7.log](test-logs/identity-v0.1.7.log)に記録します。最終SHA・容量はパッケージ生成後の別添記録で確認します。

## 0.1.7-preview1 — ローカル53×16評価版（履歴）

 compact表示を53×16へ拡大したDEBを作成し、2026-11-29にユーザーの実機確認を経て採用しました。6×10フォント、40×12表示、80×25のPTYを維持します。詳細と採用済みDEBのSHAは[導入・採用記録](viewport-53x16-trial-ja.md)を参照してください。今回の掲載文・文書更新でDEBは再梱包せず、公開・提出は別途の指示待ちです。以下は、変更の基となったv0.1.6配布時のノートを履歴として保持しています。HOMEとShift+Spaceの動作確認も受領済みです。

## v0.1.6 — HOME起動とShift+Spaceの修正（履歴）

ユーザーから2026-11-28に「OKです。現実装を採用します。」との判断を受領しました。v0.1.5の欠字限定システムフォント補完を採用済みとして維持します。既存の6×10／8×13 BDFに字形がある文字はそのまま描き、欠字だけをインストール済みのシステムフォントから補います。新しい日本語フォントは同梱・ダウンロードしません。今回、日本語描画のアルゴリズムは変更していません。

## 修正内容

子シェルと`-- command`で指定したコマンドは、ランチャーの作業ディレクトリではなく`$HOME`から起動します。子の`HOME`と`PWD`も揃えます。`HOME`が未設定または空なら起動ユーザーのアカウント情報からホームを取得します。明示されたHOMEが相対パス、存在しないディレクトリ、アクセス不能な場所なら起動エラーとし、別の場所で黙って起動しません。GUI本体の作業ディレクトリや親環境は変更しないため、相対アセット・キャプチャの基準は維持します。相対コマンドやPATHの相対要素はHOME基準になるので、別の場所のスクリプトは絶対パスで指定してください。

Shift+Spaceは通常のスペース（`0x20`）として子端末へ送ります。従来libvtermが生成していたCSI-uの`ESC[32;2u`がシェルで部分的に解釈され、`;2u`が入力される問題を修正しました。スペースだけShiftを除外し、他の文字・Shift+Tabの挙動は維持します。Alt+SpaceのESC接頭辞、Ctrl+SpaceのNULも維持します。evdev、SDL、仮想キーから共通のモデル送信経路に適用します。

## 導入

ZRTermと他のfbdevアプリを終了してから、実機上で更新してください。実行時は一般ユーザーを使います。

```sh
sudo apt install ./zrterm_0.1.6-rev1_arm64.deb
zrterm
```

起動後、`pwd`と`printf '%s\n' "$HOME"`の表示を確認し、Shift+Spaceで通常の空白が入ることをお試しください。日本語の比較用デモ`zrterm --japanese-demo`、largeを選ぶ`--large`、比較用の`--no-system-font`と明示フォントの`--system-font PATH`は維持します。[v0.1.5の比較手順と採用記録](system-font-trial-ja.md)も保存しています。

## 検証と維持する仕様

Linux Debug／ARM64 Releaseのビルドが成功しました。CTest 6/6、PTY 12/12、コア15/15、入力24/24、SDLと実PTYの統合19/19、日本語ピクセル比較29/29、読み取り専用ARM64パッケージ検証13/13を確認しました。HOME/PWD/実cwdの一致、親cwdと環境の不変、HOME未設定・空・不正値、再起動、左右Shiftのスペース送信を含みます。manifest/package validatorは成功し、保存済み公式ポリシーと2026-11-27カタログによるメタデータ検証はエラー0件・警告0件です。記録は[test-logs/identity-v0.1.6.log](test-logs/identity-v0.1.6.log)に保存しています。

仮想画面とPTYは80×25、可視範囲は50×15／40×12、全角は2セルです。Fnの追従・パン・サイズ切替、AUTO/MANのステータス色、Sym修正、Fn+Esc終了は維持します。表示名ZRTerm、コマンドとDebianパッケージ名zrterm、共有コードZRTM、既存アイコンも変更しません。

旧パッケージはユーザーが手動削除する方針を維持し、`Conflicts`／`Replaces`、移行処理、旧名互換リンク、削除スクリプトは追加しません。既存v0.1.5以前のタグ・Release・配布ファイルも変更しません。

日本語補完の採用はユーザーの判断であり、開発側の実機接続テストや性能ベンチマークを実施したという意味ではありません。今回のHOME／Shift+Space修正の実機確認は配布後にお願いします。IME、任意の言語の組版、スクロールバック等は未対応のままです。ストア用動画は後ほどユーザーが作成予定で、ストア提出・コード予約・リポジトリの公開範囲変更は行いません。

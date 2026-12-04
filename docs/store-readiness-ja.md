# ZRTermのストア準備・ガイドライン点検

## 現在：1.1正式公開・ストア更新の正式配信完了（2026-12-04 16:31 JST確認）

mainへの反映と[v1.1正式GitHub Release](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/tag/v1.1)の公開を完了しました。DEB・対応ソース・SHA256SUMSは未ログインで取得でき、チェックサム検証と原本一致を確認済みです。preview5から機能変更はなく、版番号と配布文書の整備のみです。**1.1のストア更新は正式配信完了です。[PR #1296](https://github.com/CardputerZero/packages/pull/1296)は公式validate成功後16:27:55 JSTにMERGEDとなり、Update APT Indexも16:31 JSTまでに成功しました。** 両地域の公開registryで1.1・review `approved`・承認済み3言語の説明と6画像、APTで版・容量・SHA-256の一致を確認済みです。両カタログの実download URLから未ログイン取得したDEBは承認原本と完全一致し、公式6画像も320×170 PNG・原本バイト一致です。初回8画像の試行は上限6画像のCLI事前検査で拒否され、その試行ではupload・branch・PR作成はありませんでした。6画像での再実行は事前検査・bufferへのDEB upload・branch pushに成功し、最後のPR API 403の後、同じbranchからbrowserでPRを作成しました。bufferから未ログイン取得したDEBも承認原本とバイト一致しています。参照URL・merge SHA・照合結果は[1.1ストア更新記録](store-submission-v1.1-ja.md)を参照してください。初回提出[PR #1094](https://github.com/CardputerZero/packages/pull/1094)は2026-12-01にMERGEDとなり、公式mainのZRTermメタデータも公開済みです。

16:22 JSTに最終6画像の承認を受領しました。1.0の画像構成の日本語40×12とEscカウントダウンをOverview 80×25と1.1ヘルプへ置き換え、提出順は53×16 AUTO、53×16 MAN、40×12、日本語53×16、Overview 80×25、1.1ヘルプです。承認済みの英語既定／日本語／簡体字中国語と最終画像は`app-builder.json`へ反映済みで、画像パス一覧は[1.1ストア更新記録](store-submission-v1.1-ja.md)に記載します。現行はOverview 80×25／Compact 53×16／Large 40×12、Fn+I/Uの段階的な拡大縮小、Fn+Hの10行ヘルプ、AUTO／MAN・手動移動・Shift+Fn+WASD端ジャンプを備えます。通常入力のリピート修正とRogue右角修正も維持します。画像参照は`app-builder.json`を正とし、1.1ヘルプ画像は320×170のネイティブアプリ描画キャプチャで、実機写真ではありません。Fn+Jスクリーンショットは未提供です。全キー仕様や完全な端末互換性への準拠を保証しません。

1.1の実機受領は確認項目1（Fn+Hの版表示）・2（シェルの`a`長押しリピート／解放停止）のみで、項目3のRogue再確認は任意・未実施です。preview5の3モードでのキーリピート・Rogue右下角OK報告は別の記録として保持します。Shift+Fn+WASDは今回未検査です。[1.1実機確認記録](device-confirmation-v1.1-ja.md)と[導入・確認](release-1.1-ja.md)を参照してください。

今回は既存アプリの更新で、新しい動画は不要です。初回提出の英語字幕付き実機動画はpreview2撮影・GPS情報除去済みのまま保持し、1.1の新機能を撮影済みとは説明しません。追加資料は運営から具体的な依頼があった場合に対応します。

配布原本はv1.1タグ（`c5f86c74975f9dfd65c26e6e606a4d8e09fd3585`）で固定します。対応ソース全217ファイルはタグと一致し、DEB同梱文書のバイト照合も同タグを基準とします。mainの後続文書・メタデータ更新による再ビルドは行いません。SHA・配布リンクは[1.1ストア提出記録](store-submission-v1.1-ja.md)を参照してください。v1.0のタグ・Release・配布物も維持します。

---

## 以下は1.0準備・初回提出時の履歴（2026-11-29）

旧本文の「現行1.0」「Fn+H未提供」「PR open・未merge」は当時の状態です。現在の仕様・公開状況は上の1.1節と新しい記録を優先してください。以下の本文・検証値・参照は履歴として保持します。

現行正式版は`1.0`です。GitHub保守の依頼に基づき、対応ソースをcommit／pushし、公開中の[v1.0 Release](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/tag/v1.0)へ検証済みDEB・対応ソース・チェックサムを登録しました。採用済み`0.1.7-preview2`と機能は同じです。preview2の実機報告とは別に、正式DEB `zrterm_1.0_arm64.deb`について1.0の実機確認完了・問題なしとの報告を受領済みです。旧Releaseの23添付資産は公開対象から除外済みで、旧Releaseのタイトル・説明・タグ・Git履歴は履歴として保持しています。**2026-11-29、正式ストア提出[PR #1094](https://github.com/CardputerZero/packages/pull/1094)を作成し、実機動画も投稿済みです。PRはopen・未mergeで、ストア掲載完了ではありません。**

## 中心となる表示機能と掲載文

掲載文は冒頭のアプリ紹介と表示範囲の2文を保ち、第3文をFn+Qによる自動／手動スクロール切替にしました。AUTOのカーソル追従からFn+W/A/S/Dの手動移動→MANへつなげ、モード色を短く示します。MANの独立した長い説明とフォントの実装説明は掲載文から削り、「欧文・日本語・中国語を表示できる」に要約しました。以下の技術仕様や制限を変更したわけではありません。

掲載文は**英語既定＋日本語`ja`・簡体字中国語`zh-CN`**です。公式CLIのlocales転送と公式カタログの多言語description例を確認しています。これは掲載文の多言語対応であり、アプリ内UIを翻訳した意味ではありません。[3] [6]

Rogueは「ある程度遊べる」という補足に留めました。任意の導入例は`sudo apt install bsdgames-nonfree`、起動例は`/usr/games/rogue`です。ZRTermに同梱せず必須依存にも加えません。実機OS・APT設定での取得可否や完全な動作互換性は保証しません。[7]

欧文や記号は同梱6×10／8×13 BDFで表示し、日本語などBDFで扱えない文字だけをインストール済みのシステムNoto CJK等からFreeTypeで補います。全角は2セルです。追加の日本語フォントは同梱・ダウンロードしません。表示できる文字と読みやすさはフォントと表示サイズに依存します。IME、スクロールバック、タブ、コピー・貼り付けは未対応です。

compactは53×16、本文318×160ピクセル、左右1pxの黒い余白、最下段10pxのステータス行です。largeは40×12、本文320×156ピクセルです。Fn+Uがcompact、Fn+Iがlargeです。compactの行高10pxは、一般的な12px以上という推奨に対して密度を優先した差分です。largeの行高は13pxです。[1]

## 終了操作とキー仕様との差分

修飾キーなしのEscは押した時点で子端末へ送信します。そのまま**1秒押すと残り時間とプログレスバーを表示し、押下開始から3秒で終了**します。表示時の残り時間は2秒で、バーも残量として減ります。途中で離すと終了を取り消します。Fn+Escは従来どおり即時終了です。Ctrl/Alt/Shift付きでは開始せず、途中の修飾キー押下、入力リセット・同期喪失、SDLのフォーカス喪失でも取り消します。長押し中のEscリピートは抑制します。

この操作はアプリ自身で実装し、OSやランチャーが外で自動処理するとは説明しません。公式仕様の長押しHOME操作へ対応するための終了経路ですが、公式が1秒／3秒を指定しているという意味ではありません。ユーザー報告では、短いEscで通常動作、約1秒保持でバー表示、離すと終了せず、約3秒保持で終了することを両表示サイズで確認しました。[2] 確認範囲は[リリースノート](release-notes-ja.md)にもまとめています。

Fn+Q／W/A/S/D／I/Uは追従・パン・サイズ切替で、公式のメディア・音量・輝度操作と異なります。Fn+HヘルプとFn+Jスクリーンショットも未提供です。テキスト端末なので、F/Z/X/Cを無修飾の方向キーにする非テキストUI向け推奨は採用していません。これらは提出時に明記し、自動メタデータ検証の成功を全キー仕様への完全準拠とは扱いません。[2]

## パッケージ・画像・権限

表示名`ZRTerm`、Debian名・実行名`zrterm`、共有コード`ZRTM`、カテゴリ`System Tools`／`Development`、作者`nyasu3w2022-auto`、アプリ本体のMIT申告を維持します。アプリ版とDEB版はともに`1.0`とし、CMakeの`PROJECT_VERSION`と`app-builder.json`の`version`を揃えます。`APP_DEBIAN_REVISION`は空文字です。7権限はnetworkのみtrueです。これは子コマンドの通信利用に対応する申告で、カメラ・マイク・IMU・追加ハードウェア・バックグラウンドサービス・外部ディスプレイはfalseです。[1]

アイコンは`assets/images/zrterm.png`（256×256）です。掲載画像は実アプリから保存した320×170の6枚のデモであり、実機写真・性能測定ではありません。使用するパスは`app-builder.json`を正とし、53×16 AUTO／MAN、40×12、両サイズの日本語表示、長押しEscの残り時間とバーを示します。53×16日本語デモ画像は実rendererとシステムNoto CJKフォントで撮り直して置換し、NO FONT／欠字の残る表示を解消しました。他5枚は不変で、large日本語画像は再撮影結果と既存画像がバイト一致です。アプリ機能変更はありません。

1.0の生成先は`dist/zrterm_1.0_arm64.deb`です。ビルド時は既存キャッシュでも`-DAPP_DEBIAN_REVISION=`を明示します。正式DEBは1,823,842 byte、SHA-256 `69083df8b613122f39cf3bdcff6ad11ac7076f8d57c3ea512a803d7a0980e591`です。preview1・preview2・旧v0.1.6はバイト列を維持し、上書きしません。

英語・日本語・簡体字中国語の採用済みストア短縮文は変更していません。1.0は版文字列を更新してビルド・最終照合済みで、対応ソースの全195ファイルはv1.0タグと一致します。mainの後続文書整理は配布物へ反映せず、同梱文書と版付きログのGitHub状態は生成時点の記録として保持しています。

## ライセンス通知と旧配布物

preview1以降の新DEBには、LVGL v9.5.0の著作権表示とMIT全文を`/usr/share/doc/zrterm/lvgl-license.txt`へ同梱しています。既存v0.1.0〜v0.1.6の7DEBのLVGL通知、旧v0.1.0〜v0.1.4に含むPhosphorの通知は別の残件です。

2026-11-29、旧Release資産を一般公開対象から外し、通知を揃えた新版から公開する方針が確定しました。旧DEB・手製ソース・SHA256SUMS・Release本文を私的に保全しました。旧Releaseの23添付資産は公開対象から除外済みで、タイトル・説明・タグ・Git履歴は保持しています。履歴に含む旧Phosphorに対応した全文通知を追補済みです。全7版の再ビルドは行いません。GitHubリポジトリは公開中です。

追加指示により、旧Releaseのタイトル・説明・タグ等の情報がGitHubに残ることは許容されています。旧ReleaseページやGit履歴を消す対応は不要で、手製の添付資産を除外する扱いとは分けます。

旧Phosphor追補用の[旧フォント通知](historical-font-notice-ja.md)と`third_party/phosphor-historical-license.txt`を用意しました。対応する公式TTFとの一致を確認し、著作権表示とMIT全文を保持しています。1.0のDEBには`/usr/share/doc/zrterm/phosphor-historical-license.txt`として同梱します。旧23添付資産は保存済み原本とハッシュ一致する私的バックアップを作成しました。GitHub上の旧Release添付資産は公開対象から除外済みです。

以前のTemplate整理では未使用画面・reactive層・サービス・音声・予約設定・デモアイコンフォント等を除去しました。[削除一覧](template-cleanup-files.md)と当時の検証記録を保持します。実行時に使う端末・PTY・入力経路、BDF、アイコン、third_party、ライセンス・上流来歴、実際に使う`.agents`ガイドは残します。

現行DEBにはsetuid/setgid、rootサービス、maintainer scripts、移行・削除スクリプト、旧名互換リンク、Conflicts/Replaces/Providesはありません。旧パッケージはユーザーが手動削除する方針です。一般ユーザーでの実機起動はユーザー確認済みで、生のプロセス一覧は掲載文へ記載しません。

## 実機確認とローカル検証

53×16のpreview1はユーザーによる実機確認と採用判断を受領済みです。preview2は修飾キーなしEscの短押し／長押しを53×16・40×12の両方でユーザーが確認し、Fn+QとFn+WASDを含む通常利用について前後とも不具合なしとの報告を受領しました。これとは別に、正式1.0について実機確認完了・問題なしとの報告を受領しました。Fn+Escはpreview2報告で特に言及されていません。OSイメージ、ハードウェアrevision、定量性能、長時間安定性、全キーの個別検査は推測しません。

1.0の実機確認記録は[1.0実機確認記録](device-confirmation-v1.0-ja.md)を参照してください。1.0のビルド・テスト結果は[test-logs/identity-v1.0.log](test-logs/identity-v1.0.log)へ実測として新規保存しました。Linux／ARM64ビルド、CTest6/6、SDL／実PTY29/29、日本語描画61/61が成功しました。preview2の[test-logs/identity-v0.1.7.log](test-logs/identity-v0.1.7.log)とpreview1の[test-logs/identity-v0.1.7-preview1.log](test-logs/identity-v0.1.7-preview1.log)は当時の記録としてそのまま保持します。ARMはクロスビルドとアーカイブ検査であり、x86_64開発ホストでARMバイナリを実行した意味ではありません。

提出前の検査記録として、2026-11-29 20:15 JSTに公式ポリシーを画像差し替え後の状態で再検査し、阻止エラー0件・警告0件でした。当時の最新カタログ commit `733ef51085232ef944d745205d0180ed9a73e096`（20:12 JST取得）の配信registry243件・main243件・open PR36件にZRTerm／zrterm／ZRTMの衝突はありませんでしたが、予約ではなく提出直前の再確認が必要との記録でした。[4] 公式CLIローカル検査はPASS、正式filenameはrevisionなしでCLI／CIに対応します。この検査時点ではdry-run・publishはいずれも未実施でした。

## 採用済みの英語字幕付き実機動画

`zrterm-preview2-demo-subtitled-en.mp4`はユーザー採用済みです。動画はDEBとは別添で、8,689,348 bytes、138.633333秒、640×412、GPS情報除去済みです。これらは動画の情報であり、1.0のDEB容量やSHAではありません。撮影時の版はpreview2で、1.0と機能は同じです。2026-11-29、[提出PRコメント](https://github.com/CardputerZero/packages/pull/1094#issuecomment-7255424024)へ投稿済みで、preview2撮影・1.0と機能同一であることを明記しています。

## ストア提出状況と残る確認

旧Releaseの23添付資産は公開対象から除外済みで、私的バックアップと旧Phosphor全文通知の追補も用意しました。1.0のDEB・対応ソース・掲載情報は照合済みで、対応コミットはv1.0タグに確定しました。2026-11-29、ログインなしでリポジトリ・Release・対応ソースを閲覧でき、3配布物を取得できることを確認しました。ダウンロードしたDEB・ソース・チェックサムは原本と一致し、旧23添付資産のURLは404でした。正式1.0の実機確認完了・問題なしとの報告を受領済みです。初回審査に必要な起動・主な機能・終了を含む実機動画は、提出PRコメントへ投稿済みです。[5]

正式ストア提出PR #1094はopen・未mergeです。公式CIの`Capture Submission to Staging/capture`と`Validate Package PR/validate`は両方successで、公式stagingへコピーされたDEBのSHA-256は元の`69083df8b613122f39cf3bdcff6ad11ac7076f8d57c3ea512a803d7a0980e591`と一致します。新規アプリの初回提出なので自動mergeされず、運営の実機動画・内容確認と手動mergeを待っています。共有コード`ZRTM`は提出済みですが、ストア掲載・確保確定ではありません。対応ソース、タグ、配布物のSHAは確定しており、公開中の配布物は同じv1.0のソースを基準とします。詳細は[1.0ストア提出記録](store-submission-v1.0-ja.md)を参照してください。

## References

[1]: https://cardputer.cc/docs/ja/CP0_dev.md "CardputerZero 開発ガイドライン"
[2]: https://cardputer.cc/docs/ja/CP0_keys.md "CardputerZero キー仕様"
[3]: https://github.com/CardputerZero/AppBuilder/blob/042356c579d728d684eccb68ed9f8669a32822bc/scripts/czdev/publish.py#L363-L380 "公式CLIの多言語メタデータ転送"
[4]: https://github.com/CardputerZero/packages/blob/main/.github/scripts/store_meta_policy.py "公式メタデータ検証"
[5]: https://cardputer.cc/docs/ja/CP0_submit.md "アプリ提出ガイド"
[6]: https://github.com/CardputerZero/packages/blob/b43bd9823d743b7a08da98e8d9a6b053d0f1eb6c/pool/main/cardflash/meta.json#L33-L43 "公式の多言語詳細説明例"
[7]: https://packages.debian.org/trixie/bsdgames-nonfree "DebianのRogueパッケージ"

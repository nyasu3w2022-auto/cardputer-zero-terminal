# 旧Phosphorフォントの通知追補

旧v0.1.0、v0.1.1、v0.1.2、v0.1.3、v0.1.4に含まれる `assets/fonts/Phosphor-Fill.ttf` について、当時省略されていたMIT通知を追補します。対象フォントの著作権表示とMIT全文は、[旧Phosphorライセンス通知](../third_party/phosphor-historical-license.txt)に省略なく収録しています。これは旧版の履歴に対応する通知であり、正式版1.0へPhosphorフォント本体を再同梱するものではありません。

## 対象ファイルと原典

対象5タグのTTFはすべて同一のGit blob `b02c4cb241bf88c7fc7b43af2f34e0f651c864fa` です。ファイルは449,252バイト、SHA-256は `a53f5d2630cab5e3b7536ecb9d69d71519a2190298c22b1f8d770dd37bc2940a`。内部のフォント名は `Phosphor-Fill`、版の文字列は `Version 2.1`、ライセンス欄は `MIT` です。v0.1.5以降の現行ツリーには、このTTFは含まれていません。

旧DEBの配置は、v0.1.0〜v0.1.2が `/usr/share/cardputer-zero-terminal/fonts/Phosphor-Fill.ttf`、v0.1.3〜v0.1.4が `/usr/share/zrterm/fonts/Phosphor-Fill.ttf` です。対応する旧ソース配布物とGit履歴では `assets/fonts/Phosphor-Fill.ttf` にあります。

旧TTFは、公式 `phosphor-icons/web` v2.1.1の固定コミット `9634e6f3bccabbc1bf2c59dc283abd283d00946d` にある [TTF原典][1] と全バイト一致します。同コミットの [LICENSE][2] は `Copyright (c) 2020-2021 Phosphor Icons` とMIT全文を保持しています。v2.1.2にも同一TTFがあるため、ここでv2.1.1を参照することは、元の取得経路や採用したnpm版を一意に特定したという意味ではありません。

TTF内のnameID 14は、公式 `phosphor-icons/homepage` の [LICENSE URL][3] を参照しています。その原典は `Copyright (c) 2020 Phosphor Icons` とMIT全文を持ち、[2020-10-04の固定コミット][4] でも同じ全文を確認できます。追補ファイルは、web側の通知とTTF内の参照先の通知をそれぞれそのまま保持します。年を統合せず、フォント内のデザイナー名から別の著作権表示を推測しません。

## 当時の不足と旧版の扱い

対象版の `assets/fonts/LICENSE.txt` は `Copyright (c) 2020 Phosphor Icons` の後に許諾文を `copies...` で省略し、`(Full MIT license text must be preserved)` という未完の文言を残していました。TTF内にもMIT全文はなく、ライセンス名と参照URLのみがありました。この追補は、その旧フォントと対応する完全な原典通知を確認できるようにするものです。

2026-11-29に承認された方針では、旧v0.1.0〜v0.1.6のRelease添付資産を一般公開対象から外し、通知を揃えた新版から公開対象にします。旧Releaseのタイトル・説明等の情報、Git履歴、タグは残します。手製のRelease添付ソースアーカイブと、旧タグから生成される自動ソースアーカイブは別のものです。旧タグや履歴にPhosphorが残ることを前提に、対象版を明示してこの通知を用意しています。

通知の追補によって旧DEB・旧ソースアーカイブ・旧Gitオブジェクトの中身が自動的に修正されるわけではありません。過去配布の法的問題が完全に解決したという保証でもありません。旧版の再ビルド、同名資産の上書き、履歴やタグの書き換えは行わず、現行版へフォント本体を戻しません。この文書の作成自体は公開・push・commit・Release操作を伴いません。

正式版1.0用に同梱すべき追補の全文ファイルは `third_party/phosphor-historical-license.txt` です。本書と [第三者コンポーネント一覧](../third_party/README.md) は、その対象と位置づけを説明します。通知追補は文書・配布通知の整備であり、アプリの機能変更ではありません。

## References

[1]: https://raw.githubusercontent.com/phosphor-icons/web/9634e6f3bccabbc1bf2c59dc283abd283d00946d/src/fill/Phosphor-Fill.ttf "公式webの旧TTFとバイト一致する固定原典"
[2]: https://raw.githubusercontent.com/phosphor-icons/web/9634e6f3bccabbc1bf2c59dc283abd283d00946d/LICENSE "公式webのCopyright 2020-2021とMIT全文"
[3]: https://raw.githubusercontent.com/phosphor-icons/homepage/master/LICENSE "旧TTF内に指定された公式homepageライセンス"
[4]: https://raw.githubusercontent.com/phosphor-icons/homepage/0c415aafd88c4255a5586dd9afc3b268a28fee3c/LICENSE "公式homepageのCopyright 2020とMIT全文の固定原典"

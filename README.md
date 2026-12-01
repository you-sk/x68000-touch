# x68000-touch

RetroArchとPX68kに、縦画面用の二段キーボード、A・Bドライブ選択、ジョイスティック、トラックパッドを追加するソース差分です。

「デバイス」で起動用ディスクをAドライブにセットし、「本体リセット」を押すと、そのディスクから起動します。Bドライブのディスクも保持されます。

## ビルド

macOS、iPhoneOS SDKを含むXcode、Metal Toolchain、Git、Python 3、開発署名とペアリング済みのiPhoneを使用します。開発時の環境はXcode 27.2、配置対象はiOS 17以降です。

1. このディレクトリで `python3 prepare.py` を実行します。上流2件の指定コミットを `work/` に取得し、ハッシュを照合して差分を適用します。
2. `xcrun devicectl list devices` で実機を確認し、環境変数 `DEVICE_ID`、`DEVELOPMENT_TEAM`、`BUNDLE_ID` に自分の実機ID、チームID、一意のアプリ識別子を設定します。
3. iPhoneのロックを解除して `./deploy.sh` を実行します。
4. 起動用メディアは各自で利用権を確認して用意します。アプリのDocuments内の `RetroArch/system/keropi/` に `iplrom.dat` と `cgrom.dat` を配置し、`RetroArch/roms/` に `human302.xdf` を置くと、次回からアイコンでPX68kとHuman68kが起動します。別の起動ディスクは「コンテンツをロード」からPX68kで開きます。

## ソースと利用条件

このプロジェクトの寄稿者が新たに作成したコードと文書はMITライセンスで提供します。対象には `prepare.py`、`deploy.sh`、独自の操作UI、および差分中の新規創作部分が含まれます。コピーや実質的な部分を再配布する際は著作権表示と許諾表示を添付してください。[MITライセンス全文](LICENSE)

差分中の上流由来の記述には、各上流のライセンスが適用されます。差分を適用したアプリを配布する際は、組み込んだ各コンポーネントの条件にも従ってください。

変更対象と取得元は [RetroArch](https://github.com/libretro/RetroArch) と [px68k-libretro](https://github.com/libretro/px68k-libretro) です。対象コミットは prepare.py に固定し、変更ファイル・追加行は changes/ に収録しています。キーテーブルはビルド時に上流コアのものを参照します。

RetroArch側のGPLv3とPX68kリポジトリのGPLv2の文書は licenses/ に収録しています。上流の個別ファイルにはそれぞれの条件があります。特にPX68kの元コードの商用利用・再配布条件と、FM音源の由来表示・商用利用条件は各文書を参照してください。[元コードの条件](https://github.com/libretro/px68k-libretro/blob/b88d0922537d018a75d7be7aa03a54e26329a9a7/doc/kero_src.txt)・[FM音源の条件](https://github.com/libretro/px68k-libretro/blob/b88d0922537d018a75d7be7aa03a54e26329a9a7/fmgen/readme.txt)

このソース差分の公開と、ビルド済みアプリやROM・OSの再配布では、配布対象と適用条件が異なります。

# marksheet-ocr ライブラリ仕様書

- 文書ID: MSOCR-SPEC
- 版: 1.0.0
- 状態: 初期実装基準
- 対象リポジトリ: cocomohacomo/marksheet-ocr
- ライセンス方針: MIT
- 対象OS: Windows 11 x64
- 基準ハードウェア: Intel Core i5、RAM 8GB、CPUのみ
- 実装言語: C++20
- 公開インターフェース: C ABI

---

## 1. 目的とスコープ

本ライブラリは、定型帳票・答案用紙・マークシートの様式を事前登録し、PDFまたはスキャン画像から指定領域を読み取り、構造化結果およびCSVを出力するオフライン動作のネイティブライブラリである。

対象は次の2系統とする。

1. OMR: 塗りつぶし、チェック、バツ、丸囲み等のマーク認識
2. 手書きOCR: 登録領域内の手書き数字・英字の認識

初期版は自由記述文章の認識を目的としない。日本語手書き文章、筆記体の自由文、印刷文字全般の汎用OCRは初期スコープ外とする。

## 2. 設計原則

- オフライン動作を必須とし、実行時のネットワーク通信を行わない。
- 8GB RAMのWindows PCで安定動作することを最優先とする。
- CoreはGUIに依存しない。様式登録GUIは別アプリケーションとする。
- C ABIを安定した公開境界とし、内部実装はC++で隠蔽する。
- OMRと手書きOCRは独立したエンジンとし、共通の文書・座標・結果モデルを利用する。
- 低信頼度を無理に確定せず、AMBIGUOUS / UNREADABLEとして返す。
- 入力形式、画像処理、認識エンジン、CSV出力を疎結合にする。
- モデルや推論ランタイムは任意依存とし、OMRだけの利用時にロードしない。
- 処理結果とエラーを再現・監査できる情報を保持する。

## 3. 対象実行環境とリソース予算

### 3.1 基準環境

| 項目 | 基準 |
|---|---|
| OS | Windows 11 x64 |
| CPU | Intel Core i5クラス、AVX2は実行時検出 |
| RAM | 8GB |
| GPU | 不使用 |
| ストレージ | SSDを推奨 |
| ネットワーク | 不要、実行時通信禁止 |
| ビルド | MSVC対応、CMake |

特定のi5世代やAVX2を必須としない。命令セット最適化は実行時検出し、汎用x64経路を必ず用意する。

### 3.2 メモリ予算

目標値は初期実装の受入基準とし、実測に基づいて改訂できる。

| 項目 | 目標 |
|---|---:|
| Core初期化時の追加常駐メモリ | 100MB以下 |
| OMR処理時の追加ピークメモリ | 300MB以下 |
| OCRモデルを含む追加ピークメモリ | 1.0GB以下 |
| 同時処理 | 初期値1ページ |
| ページ画像 | 必要ページのみ保持 |
| モデルロード | OCR利用時のみ遅延ロード |

上記はプロセス全体のWindows使用量ではなく、ライブラリが追加で消費するメモリの目標値である。PDFiumや推論ランタイムの実測値を含め、ベンチマークで記録する。

### 3.3 メモリ制御規則

- ページ単位で処理し、全ページ画像を一括展開しない。
- ページ処理完了後に一時バッファを解放する。
- 画像の複製を避け、所有権を明確にしたバッファ参照を利用する。
- 並列ページ処理は初期設定で無効、または1に制限する。
- OCRモデルは明示的な設定またはOCR項目の存在時にのみロードする。
- 大きな画像は最大ピクセル数・最大寸法で制限し、必要なら縮小または拒否する。
- メモリ確保失敗を捕捉し、MS_ERROR_OUT_OF_MEMORYとして返す。
- ユーザー設定で上限値を変更可能とする。ただし安全上限を超える設定は拒否する。

## 4. 対応入力

### 4.1 初期対応形式

- PDF: PDFiumアダプター経由
- PNG
- JPEG

TIFFは拡張候補とし、初期必須形式には含めない。

### 4.2 共通入力モデル

PDFページおよび画像ファイルは内部のPageImage表現に正規化する。後続処理は入力形式を意識しない。

### 4.3 PDF仕様

- 複数ページ対応
- ページ単位のレンダリング
- レンダリングDPI指定
- 暗号化・破損PDFのエラー処理
- ページサイズと向きの取得
- PDFium依存はアダプター内に閉じ込める

標準レンダリングDPIは300とする。メモリ上限に達する場合は処理を中止し、暗黙に精度を落とさない。

### 4.4 画像入力仕様

- PNG/JPEGの読み込み
- EXIF向き情報がある場合の適用
- 色空間の統一
- グレースケール化は処理段階で必要に応じて実施
- 入力寸法・画素数・デコード後メモリの上限検査

## 5. 座標系と位置合わせ

### 5.1 標準座標系

テンプレート座標は左上原点の正規化座標とする。ページ幅・高さをそれぞれ1.0とし、矩形は[x, y, width, height]で表す。

座標値は0以上1以下、width/heightは正数とする。ページ範囲を超える矩形はテンプレート検証エラーとする。

### 5.2 位置合わせ

対応機能:

- 用紙寸法・縦横の確認
- 90度単位の回転補正
- 軽度の傾き補正
- 登録アンカーによる位置合わせ
- 必要に応じた射影変換
- 位置合わせ品質スコアの算出

位置合わせ品質が設定された下限を下回る場合、認識結果を確定せずALIGNMENT_FAILEDを返す。変換後のROIがページ外に出る場合も同様に扱う。

## 6. テンプレート仕様

テンプレートはUTF-8 JSONとする。schema_versionを必須とし、バージョン間の互換性を検証する。

### 6.1 共通項目

- template_id
- schema_version
- ページ基準寸法・向き
- alignment設定
- anchors
- fields
- OMRグループ定義
- 認識しきい値プロファイル参照

各fieldは一意なid、type、rect、recognition設定を持つ。

### 6.2 初期field type

- omr
- handwriting_text

将来拡張用の型を追加できるが、未知の型は黙って無視せずテンプレートエラーとする。

### 6.3 OMR項目

mark_type:

- filled_circle
- filled_rectangle
- checkbox
- check
- cross
- circle_outline

判定領域は外枠全体ではなく、内側マスクを指定できる。枠線や印刷ガイドが判定値を汚染しないよう、inner_regionまたはinset設定を持つ。

### 6.4 手書き文字項目

recognition設定:

- charset
- min_length
- max_length
- case_policy
- model_profile
- confidence_threshold
- preprocessing_profile

初期charsetプリセット:

- digits
- uppercase_latin
- lowercase_latin
- alphanumeric
- custom

### 6.5 テンプレート検証

ロード時に以下を検証する。

- JSON構文
- schema_version
- field idの重複
- 座標範囲・矩形サイズ
- field typeとrecognition設定の整合性
- OMRグループ参照
- min_length <= max_length
- 未知の必須設定
- 不正な数値・NaN・Infinity

エラー位置と対象field idを診断情報として返す。

## 7. OMRエンジン

### 7.1 対象

- 塗りつぶし丸
- 塗りつぶし四角
- チェックボックス
- チェック
- バツ
- 丸囲み

### 7.2 処理

1. ROI抽出
2. グレースケール・局所コントラスト調整
3. 二値化または濃度特徴抽出
4. 印刷枠・ガイド線の除外
5. 内部領域の画素統計
6. 線分・輪郭特徴抽出
7. 判定スコア算出
8. 閾値・曖昧領域による分類

### 7.3 結果

- MARKED
- UNMARKED
- AMBIGUOUS

OMR判定はスコアと適用プロファイルを詳細結果に記録する。単一閾値で全帳票を処理する設計にはしない。テンプレート単位で校正可能とする。

### 7.4 選択肢グループ

- single_choice
- multiple_choice
- required
- optional

単一選択グループで複数マークが検出された場合はMULTIPLE_MARKS状態を返す。複数選択を単一選択として自動補正してはならない。

## 8. 手書きOCRエンジン

### 8.1 初期対象

- 手書き数字
- 手書き英大文字・小文字
- 固定または範囲指定の文字数
- 項目単位の文字種制約

自由記述文章、日本語手書き文章、筆記体は初期対象外とする。

### 8.2 処理方式

- ROI正規化
- ノイズ・背景補正
- 文字列領域の検出
- 小型ニューラルモデルによる認識
- charset制約の適用
- 候補・信頼度の算出
- 長さ・文字種バリデーション

文字列認識は文字単位切り出し方式だけに限定しない。文字接触や間隔揺らぎに対応するため、CTC系モデルを評価対象とする。

### 8.3 推論ランタイム

ONNX Runtimeは任意バックエンドとする。OMRのみの構成ではリンク・ロードを必須としない。CPU実行を標準とし、GPUを要求しない。

モデルは外部ファイルとして配布・指定し、Core本体へ埋め込まない。モデルのライセンス、学習データ条件、再配布条件を個別に確認する。

### 8.4 認識結果

- RECOGNIZED
- AMBIGUOUS
- UNREADABLE
- INVALID_TEXT

項目全体の信頼度と、取得可能な場合は文字単位の信頼度を保持する。低信頼度文字を推測で補完しない。

## 9. 共通結果モデル

各field resultは以下を持つ。

- document_id
- page_index（0始まり）
- field_id
- value
- status
- confidence
- engine_id
- error_code
- diagnostic情報

通常結果と詳細診断情報を分離して取得できるようにする。信頼度の定義はエンジン間で同一とは限らないため、engine_idとconfidence_kindを記録する。

## 10. CSV出力

### 10.1 通常CSV

1文書1行を基本とし、field idを列名にする。複数ページ文書ではdocument_idとpage_indexを含む出力モードを提供する。

### 10.2 詳細CSV

1 field result 1行とし、以下を含む。

document_id,page_index,field_id,value,status,confidence,engine_id,error_code

### 10.3 CSV規則

- UTF-8を標準とする。
- RFC 4180に準拠する。
- 区切り文字・引用符・改行を正しくエスケープする。
- Excel利用向けUTF-8 BOMはオプションとする。
- 値の中に改行やカンマがあっても列構造を壊さない。
- ファイル出力失敗は明示的なエラーとする。

## 11. 公開C ABI

### 11.1 原則

- 公開ヘッダーはC互換とする。
- 不透明ハンドルを使用する。
- すべての関数は戻り値のstatus codeで成功・失敗を通知する。
- C++例外をABI境界の外へ出さない。
- 生成したオブジェクトは対応するdestroy関数で解放する。
- 呼び出し側メモリとライブラリ所有メモリを混在させない。
- API構造体にはstruct_sizeとapi_versionを設け、将来拡張に備える。

### 11.2 API概念

- ms_create / ms_destroy
- ms_get_version
- ms_template_load / ms_template_destroy
- ms_template_validate
- ms_process_file
- ms_process_image_buffer
- ms_result_get_summary
- ms_result_get_field
- ms_result_write_csv
- ms_result_write_detail_csv
- ms_result_destroy
- ms_get_last_error

実際の関数宣言・所有権・文字列エンコーディング・スレッド安全性はAPI_SPECで定義する。パスと文字列はUTF-8を標準とし、WindowsのUTF-16境界変換は内部で行う。

## 12. エラーコード

初期エラー分類:

- MS_OK
- MS_ERROR_INVALID_ARGUMENT
- MS_ERROR_INVALID_TEMPLATE
- MS_ERROR_UNSUPPORTED_FORMAT
- MS_ERROR_FILE_NOT_FOUND
- MS_ERROR_FILE_READ
- MS_ERROR_FILE_WRITE
- MS_ERROR_PDF_DECODE
- MS_ERROR_IMAGE_DECODE
- MS_ERROR_ALIGNMENT_FAILED
- MS_ERROR_OUT_OF_MEMORY
- MS_ERROR_MODEL_NOT_FOUND
- MS_ERROR_MODEL_LOAD
- MS_ERROR_INFERENCE
- MS_ERROR_CANCELLED
- MS_ERROR_INTERNAL

field単位の認識不能と文書全体の処理失敗は区別する。1項目のUNREADABLEを文書全体のAPI失敗にしない。

## 13. スレッド・並列処理

- Contextは内部状態を持つため、同一Contextの同時利用可否をAPI仕様で明示する。
- 初期実装は1 Contextにつき1処理を基本とする。
- 並列化は複数Contextまたは明示的なワーカープールで行う。
- 8GB環境ではデフォルト並列度1とする。
- PDFレンダリングとOCR推論の内部スレッド数にも上限を設定する。
- キャンセルはページ境界およびfield境界で確認する。

## 14. セキュリティ・堅牢性

- 入力ファイルサイズ、ページ数、画像寸法、総画素数に上限を設ける。
- 不正なJSON、破損画像、異常な座標でクラッシュしない。
- パス文字列の扱いで意図しないディレクトリ参照を防ぐ。
- 一時ファイルは原則作成しない。必要な場合はユーザー指定または安全な一時領域を利用する。
- 外部通信・テレメトリを実装しない。
- モデルファイル読み込み時に形式・サイズを検証する。
- 全エラー経路でハンドル・バッファを解放する。

## 15. 依存ライブラリ方針

| 依存 | 方針 |
|---|---|
| C++20 / STL | 必須 |
| CMake | 必須 |
| PDFium | PDF入力アダプター |
| PNG/JPEG decoder | 軽量な実装を選定 |
| OpenCV | 原則必須にしない |
| ONNX Runtime | OCR利用時のみ任意 |
| Qt | Editor専用、Core非依存 |

採用前にライセンス、静的・動的リンク条件、Windows配布方法、サイズ、脆弱性情報を確認する。MITライセンスとの両立は依存ごとに検証し、MITでない依存をMITと誤表示しない。

## 16. ビルド・配布

- Windows x64を初期リリース対象とする。
- MSVC + CMakeを標準ビルド環境とする。
- Debug / Releaseを提供する。
- 静的ライブラリとDLLのどちらを提供するかは依存のライセンスと配布サイズを評価して決定する。
- 公開ヘッダー、ライブラリ、必要な依存DLL、モデルを分離する。
- OCRモデルなしでもOMR機能を利用可能にする。
- オフライン環境でビルド・実行できる手順を文書化する。

Linuxは将来の移植対象とし、初期受入基準には含めない。

## 17. 性能・品質の受入基準

初期段階では正解率の数値を根拠なく保証しない。独立した評価データセットを整備して測定し、対象帳票ごとに適用可能範囲を明示する。

必須測定:

- OMR accuracy
- False Positive / False Negative
- Ambiguous rate
- Character accuracy
- Field exact match
- Alignment error
- page processing time
- peak RSS
- model load time
- cold / warm inference time

テスト条件:

- 300 / 200 / 150 dpi
- 回転・傾き・縮尺変化
- 薄い鉛筆・濃い筆記・消し跡
- 複数選択・未記入・枠外記入
- JPEGノイズ・汚れ・低コントラスト
- 文字接触・かすれ・文字サイズ差
- 複数ページPDF
- 破損・巨大・暗号化入力

## 18. 初期実装の完了条件

1. Windows 11 x64 / MSVC / CMakeで再現可能にビルドできる。
2. PDF・PNG・JPEGを共通PageImageに変換できる。
3. JSONテンプレートをロード・検証できる。
4. 正規化座標からROIを正しく抽出できる。
5. アンカー位置合わせと失敗判定が動作する。
6. OMRの3状態判定が動作する。
7. 数字・英字の手書きOCRを任意モデルで実行できる。
8. 通常CSV・詳細CSVを出力できる。
9. C ABIから全機能を利用できる。
10. 8GB環境でメモリ・速度を測定し、上記予算に対する結果を記録できる。
11. オフライン実行を確認できる。
12. 依存ライセンスとモデル再配布条件を確認できる。

## 19. 初期版の非目標

- 日本語手書き文章の全文OCR
- 汎用的な帳票レイアウト自動理解
- クラウドOCR・外部API
- GPU必須処理
- 大規模言語モデル
- GUIをCoreへ内包すること
- 認識不能箇所を推測で自動補完すること
- 初期段階で全種類の帳票に対する精度保証

## 20. 仕様変更管理

本書をライブラリCoreの初期実装基準とする。Editorの画面仕様、テンプレートJSONの詳細スキーマ、C ABIの個別宣言、ベンチマーク手順はそれぞれ独立文書で詳細化する。

仕様変更時は、変更理由、互換性への影響、メモリ・性能への影響、追加テストを記録する。公開APIとテンプレートのschema_versionは後方互換性を考慮して管理する。

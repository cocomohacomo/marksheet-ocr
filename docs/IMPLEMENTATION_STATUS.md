# Implementation status

基準仕様: [SPECIFICATION.md](SPECIFICATION.md) v1.0.0  
実装ブランチ: `feature/core-bootstrap`

## Increment 0.1.0

| 領域 | 状態 | 備考 |
|---|---|---|
| C++20 / CMake基盤 | 実装 | 外部依存なし |
| C ABI / opaque context | 初期実装 | ABI versionとstruct_size検証 |
| 共通画像View | 初期実装 | GRAY8 / RGB24 / RGBA32、借用バッファ |
| 正規化ROI | 初期実装 | ページ座標から画素範囲へ変換 |
| OMR 3状態 | 初期実装 | 暗画素占有率による基礎判定のみ |
| JSONテンプレート | 未実装 | 次段階 |
| PNG/JPEGデコード | 未実装 | 次段階 |
| PDFiumアダプター | 未実装 | 次段階 |
| 位置合わせ | 未実装 | 次段階 |
| check/cross/circle形状判定 | 未実装 | 次段階 |
| CSV | 未実装 | 次段階 |
| Handwriting OCR | 未実装 | ONNX任意バックエンドとして後続 |
| Windows実測ベンチマーク | 未実施 | MSVC環境で測定が必要 |

## 既知の制約

- 現在のOMRはROI内の暗画素比率だけを判定する。マーク種別、枠線除外、局所コントラスト、位置合わせは未対応。
- 画像Viewの最大寸法は30,000px、最大画素数は120Mに制限している。
- 初期実装は1回の評価でROI全画素を走査する。大規模画像の性能測定は未実施。
- APIの初期ABIを公開した段階であり、v1.0安定ABI確定前に互換性レビューを行う。

## 次の実装順

1. JSON template schemaと厳格なロード・検証
2. Template field / OMR group / resultモデル
3. ROIとinner_regionの幾何テスト
4. PNG/JPEG decoder adapter
5. 形状別OMR特徴量と校正プロファイル
6. アンカー位置合わせと失敗判定
7. CSV writer
8. PDFium adapter
9. Windows CI、ASan相当検査、8GB実測
10. OCR backend interfaceとモデル評価

# roBa ZMK Config - Claude Code Guide

## リポジトリ概要

roBa 分割キーボードの ZMK ファームウェア設定。右半分にトラックボール（PMW3610）搭載。

## 主要ファイル

| ファイル | 役割 |
|---|---|
| `config/roBa.keymap` | キーマップ・ジェスチャー設定（メイン） |
| `config/west.yml` | ZMK 依存関係 |
| `boards/shields/roBa/roBa_R.overlay` | 右半分ハードウェア設定・input-processors 登録 |
| `zephyr/module.yml` | ローカルモジュール（zmk-mouse-gesture-multi）の登録 |
| `zmk-mouse-gesture-multi/` | マウスジェスチャーのローカルフォーク（独自改造済み） |

## ブランチ運用

- メインブランチ: `main`
- Windows 用ブランチ: `windows-pc`
- 変更は明示的に指示がない限り、**main と windows-pc の両方に適用する**
- 両ブランチはマージせず、それぞれ独立した完成形として維持する
- **ショートカットキーの変更**（`&kp`/`&mt`/`&lt` のキーコードやジェスチャーのバインド）を行う場合は、windows-pc への適用方法をユーザーに確認してから作業する
- 大きな機能追加の場合は feature ブランチを切って main にマージ

## レイヤー構成

| 番号 | 名前 | 呼び出し方 |
|---|---|---|
| 0 | default_layer | 常時 |
| 1 | FUNCTION | 右スペース長押し |
| 2 | NUM | 左バックスペース長押し / 左スペース長押し |
| 3 | CURSOR | セミコロン長押し |
| 4 | MOUSE | トラックボール移動で自動 (automouse) |
| 5 | SCROLL | scroll-layers 設定 |
| 6 | GESTURE | 未使用（予約） |
| 7 | layer_7 | LANG2 長押し（Bluetooth 設定等） |

## Mac / XREAL AURA（Android XR）自動切替

- 基本は AURA でも Mac と同じキーを送る。AURA 側で「設定 › 入力 › 物理キーボード › 修飾キー」の Action key を Ctrl にしておく前提で、⌘C などは Android アプリでは Ctrl、Casement（Mac アプリをウインドウ単位で持ち込むアプリ）の Mac ウインドウでは ⌘ として効く
- 例外として、BT プロファイル `AURA_BT`（現在 4）に出力しているときだけ、ジェスチャーの一部を Android 用のキーに差し替える（O 左右: Alt+(Shift+)Tab、O 上: AC Home、P 左右: AC Back/Forward、P 下: PrintScreen）
- AURA 用のキーには ⌘(Meta) を使わないこと（上の設定で Ctrl 扱いになるため）
- 仕組み: ローカルモジュールに追加した `zmk,behavior-os-switch`（`zmk-mouse-gesture-multi/src/behaviors/behavior_os_switch.c`）。押した瞬間の出力先で判定するので、再起動・スリープ後も自動で追従する
- `config/roBa.keymap` 冒頭の `OS_KP(名前, Macのキー, AURAのキー)` で定義し、ジェスチャーなどでは `&os_mission` のように使う
- このしくみは main のみ（windows-pc には入れていない）

## マウスジェスチャー設定

### 仕組み

- トラックボール搭載キー（I / O / P）を長押し（300ms）しながらトラックボールを動かすとジェスチャーが発動
- `&mouse_gesture_kp INSTANCE_ID KEY` の形式でキーマップに記述
- インスタンスごとに別々のジェスチャーを設定できる（独自改造済みモジュール）
- **重要:** デフォルトレイヤーと MOUSE レイヤー（layer 4）の両方に同じバインディングを設定すること（MOUSE レイヤーに設定しないとトラックボール移動中にジェスチャーが無効になる）

### インスタンス一覧

| instance-id | キー | 宣言ノード |
|---|---|---|
| 0 | O ボタン | `zip_mouse_gesture_0` |
| 1 | I ボタン | `zip_mouse_gesture_1` |
| 2 | P ボタン | `zip_mouse_gesture_2` |

### 現在のジェスチャー割り当て

**O ボタン (instance 0)**
| 方向 | アクション |
|---|---|
| 左 | Ctrl+← (仮想デスクトップ左) |
| 右 | Ctrl+→ (仮想デスクトップ右) |
| 上 | Ctrl+↑ (Mission Control) |
| 下 | Cmd+W (タブを閉じる) |

**I ボタン (instance 1)**
| 方向 | アクション |
|---|---|
| 左 | Ctrl+Shift+Tab (前のタブ) |
| 右 | Ctrl+Tab (次のタブ) |
| 上 | Cmd+Shift+T (閉じたタブを再度開く) |
| 下 | Cmd+W (タブを閉じる) |

**P ボタン (instance 2)**
| 方向 | アクション |
|---|---|
| 左 | Cmd+← |
| 上 | Cmd+Option+F |
| 右 | Cmd+→ |
| 左→下 | Cmd+1 |
| 右→下 | Cmd+4 |
| 下→左 | Cmd+2 |
| 下→右 | Cmd+3 |

### 新しいジェスチャーインスタンスを追加する手順

1. `config/roBa.keymap` にジェスチャーノードを追加:
```dts
/ {
    zip_mouse_gesture_N: zip_mouse_gesture_N {
        compatible = "zmk,input-processor-mouse-gesture";
        #input-processor-cells = <0>;
        instance-id = <N>;
        enable-eager-mode;

        gesture_name {
            pattern = <GESTURE_LEFT>;       // GESTURE_LEFT/RIGHT/UP/DOWN
            bindings = <&kp XXX>;
        };
        // 複数ステップ例: 左→下
        multi_step {
            pattern = <GESTURE_LEFT GESTURE_DOWN>;
            bindings = <&kp XXX>;
        };
    };
};
```

2. `boards/shields/roBa/roBa_R.overlay` の input-processors に追加:
```dts
input-processors = <&zip_mouse_gesture_0>, <&zip_mouse_gesture_1>, <&zip_mouse_gesture_2>, <&zip_mouse_gesture_N>;
```

3. デフォルトレイヤーと MOUSE レイヤーのキーを `&mouse_gesture_kp N KEY` に変更

## デフォルトレイヤー キーマップ

```
Q    W    E    R    T    |    Y    U(hold=_)  I(gesture1)  O(gesture0)  P(gesture2)
A    S    D    F    G    |   ESC   H    J    K    L    Enter
Z    X    C    V    B    : | ;(3)  N    M(hold=_)  ,(hold=-)  .(hold=?)  @(hold=Alt)
Ctrl Alt  Win  Lang2(7)  Shift  Lang1(3) | BS(2)  Space(1)  Del
```

## MOUSEレイヤー同期ルール

**デフォルトレイヤーを変更した場合は、必ずMOUSEレイヤー（layer 4）も同じ内容に更新すること。**

### ルール

- MBボタン（`&mkp_exit_AML MB1/2/3/4/5`）はそのまま維持
- ジェスチャーキー（`&mouse_gesture_kp N KEY`）はそのまま維持
- それ以外の全キーは `&to_layer_0 KEY` 形式でデフォルトレイヤーのタップキーと一致させる
- タップキーがないキー（`&mo N` 等）は `&trans` にする

### 対応表の例

| デフォルトレイヤー | MOUSEレイヤー |
|---|---|
| `&kp X` | `&to_layer_0 X` |
| `&mt MOD X` (tap=X) | `&to_layer_0 X` |
| `&lt N X` (tap=X) | `&to_layer_0 X` |
| `&sk X` | `&to_layer_0 X` |
| `&mo N` (タップなし) | `&trans` |
| `&mouse_gesture_kp N KEY` | そのまま維持 |
| `&mkp_exit_AML MBx` | そのまま維持 |

## コミット＆プッシュ

変更後は必ず両ブランチにコミット＆プッシュする:
```bash
# main への適用
git add config/roBa.keymap  # または変更したファイル
git commit -m "変更内容の説明"
git push origin main

# windows-pc への適用（ショートカット以外は同じ変更を適用）
git checkout windows-pc
# 同様の変更を適用してコミット＆プッシュ
git push origin windows-pc
git checkout main
```

#include "FrameBufferEmulator.h"
#include <vector>


const int BPP = 3; // 1ピクセルあたりのバイト数

std::vector<int> currentBlock = { 1, 4, 1, 3, 2, 4 }; // 1回分のブロックの状態を表す配列
std::vector<std::vector<int>> history; // 全ての履歴を保存する「配列の配列」
int currentStep = 0; // 現在表示している履歴の番号

// ブロックが左から 1, 2, 3, 4, 5 になっているかチェック
bool isComplete(const std::vector<int>& block) {
    if (block.size() != 5) return false;
    for (int i = 0; i < 5; ++i) {
        if (block[i] != i + 1) return false;
    }
    return true;
}


// 初期化処理（最初に1回だけ呼び出される）
void FrameBufferEmulator::initUser()
{
    // 最初の状態を履歴の0番目に保存
    history.push_back(currentBlock);

    // 完成状態になるまで計算を繰り返して、履歴を作り置きする
    // （※無限ループ対策として念のため最大回数100を設定）
    int max_loops = 100;
    while (!isComplete(currentBlock) && max_loops > 0) {

        // ブロックの一番下の列を入れるための変数を作る
        int bottomBlocks = 0;

        // 仮置き用の配列を作る
        std::vector<int> nextBlock;

        for (int i = 0; i < currentBlock.size(); ++i) {
            if (currentBlock[i] > 0) {
                // 一番下の行を引いた回数分、変数に足す
                bottomBlocks++;

                // 1段分削る（-1する）。
                // もし0になったら配列に入れないことで、自動的に左詰めになる
                if (currentBlock[i] - 1 > 0) {
                    nextBlock.push_back(currentBlock[i] - 1);
                }
            }
        }

        // 最後の列に変数を足す
        nextBlock.push_back(bottomBlocks);

        // 仮置き用の配列の中身を Block に上書きする
        currentBlock = nextBlock;

        // 操作後の状態を履歴に追加
        history.push_back(currentBlock);

        max_loops--;
    }
}


// 描画処理（毎フレーム呼び出される）
void FrameBufferEmulator::drawUser(unsigned char* buff, int mode, int keyLevel, int keyTrigger)
{
    if (keyTrigger == SDLK_RIGHT && currentStep < history.size() - 1) {
        currentStep++; // 次の履歴へ
    }
    if (keyTrigger == SDLK_LEFT && currentStep > 0) {
        currentStep--; // 前の履歴へ戻る
    }

    // 現在のステップの配列を取得
    std::vector<int> targetBlock = history[currentStep];


    // ブロックの描画処理
    // ブロック1つのサイズと、描画を始める基準の座標（左下）
    int blockSize = 40;
    int startX = 50;  // 左から50pxの位置
    int startY = 400; // 上から400pxの位置（ここを底辺とする）

    // 列の数だけループ
    for (int col = 0; col < targetBlock.size(); ++col) {
        int colheight = targetBlock[col]; // その列のブロックの数

        // その列にあるブロックの数だけ、下から上へ積むようにループ
        for (int row = 0; row < colheight; ++row) {

            // ブロックを描く座標を計算（間には2pxの隙間を空ける）
            int x = startX + col * (blockSize + 2);
            int y = startY - row * (blockSize + 2);

            // メモを再現：最後の列（新しく積まれた列）は「白」、それ以外は「黒」
            int colorR = 0, colorG = 0, colorB = 0; // デフォルトは黒

            if (col == targetBlock.size() - 1) {
                // 最後の列なら白にする
                colorR = 255; colorG = 255; colorB = 255;
            }

            // 四角形（ブロック）を塗りつぶして描画
            for (int dy = 0; dy < blockSize; ++dy) {
                for (int dx = 0; dx < blockSize; ++dx) {
                    int drawX = x + dx;
                    int drawY = y + dy;

                    // 画面外にはみ出さないようにチェック
                    if (drawX >= 0 && drawX < width && drawY >= 0 && drawY < height) {
                        int index = (drawY * width + drawX) * BPP;
                        buff[index + 0] = colorR;
                        buff[index + 1] = colorG;
                        buff[index + 2] = colorB;
                        if (BPP == 4) buff[index + 3] = 255;
                    }
                }
            }
        }
    }
}

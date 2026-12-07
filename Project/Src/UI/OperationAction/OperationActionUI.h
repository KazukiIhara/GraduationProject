#pragma once
#include "UI/BaseUI.h"
#include <string>

class Player;

/// <summary>
/// アクション時の操作方法UI
/// </summary>
class OperationActionUI : public BaseUI
{
public:
	OperationActionUI() = default;
	~OperationActionUI() override = default;

	void Initialize() override;
	void Update() override;
	void Draw() const override;

	void SetPlayer(Player* player) { player_ = player; }

private:

	Player* player_ = nullptr; // プレイヤーの参照

	bool isDisplay_ = false; // 表示状態

	const std::string_view text_ = "Lスティック : 移動\nRスティック : カメラ\nR : 攻撃\nB : ダッシュ\n"; // 表示テキスト
	const LGF::Vector2 kBasePosition = { 1280.0f * 0.13f, 720.0f * 0.92f }; // 基準位置

};

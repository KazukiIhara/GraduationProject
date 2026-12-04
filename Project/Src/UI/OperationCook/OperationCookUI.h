#pragma once
#include "UI/BaseUI.h"
#include <string>

class Player;

/// <summary>
/// 調理時の操作方法UI
/// </summary>
class OperationCookUI :  public BaseUI
{
public:
	OperationCookUI() = default;
	~OperationCookUI() override = default;

	void Initialize() override;
	void Update() override;
	void Draw() const override;

	void SetPlayer(Player* player) { player_ = player; }

private:

	Player* player_ = nullptr; // プレイヤーの参照

	bool isDisplay_ = false; // 表示状態

	const std::string_view text_ = "左Joy-Con振り : 中華鍋を振る"; // 表示テキスト
	const LGF::Vector2 kBasePosition = { 1280.0f * 0.18f, 720.0f * 0.96f }; // 基準位置
};


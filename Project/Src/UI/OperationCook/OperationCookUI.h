#pragma once
#include "UI/BaseUI.h"
#include <string_view>

class Player;
class CookingSystem;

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
	void SetCookingSystem(const CookingSystem* cookingSystem) { cookingSystem_ = cookingSystem; }

private:

	Player* player_ = nullptr; // プレイヤーの参照
	const CookingSystem* cookingSystem_ = nullptr; // 調理システムの参照

	bool isDisplay_ = false; // 表示状態

	std::string_view text_; // 調理中または消火中の操作案内
	const LGF::Vector2 kBasePosition = { 1280.0f * 0.5f, 720.0f * 0.93f }; // 基準位置
};


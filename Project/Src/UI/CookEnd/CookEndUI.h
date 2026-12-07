#pragma once
#include "UI/BaseUI.h"
#include <string_view>

class Player;
class CookingSystem;

class CookEndUI : public BaseUI
{
public:

	CookEndUI() = default;
	~CookEndUI() override = default;

	void Initialize() override;
	void Update() override;
	void Draw() const override;

	void SetPlayer(Player* player) { player_ = player; }
	void SetCookingSystem(const CookingSystem* cookingSystem) { cookingSystem_ = cookingSystem; }

private:

	Player* player_ = nullptr; // プレイヤーの参照
	const CookingSystem* cookingSystem_ = nullptr; // 調理システムの参照

	bool isDisplay_ = false; // 表示状態

	std::string_view text_; // 火元の状態に応じた操作案内
	const LGF::Vector2 kBasePosition = { 1280.0f * 0.5f, 720.0f * 0.85f }; // 基準位置

};

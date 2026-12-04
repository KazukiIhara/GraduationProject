#pragma once
#include "UI/BaseUI.h"
#include <string>

class Player;

class CookInteractUI : public BaseUI
{
public:

	CookInteractUI() = default;
	~CookInteractUI() override = default;

	void Initialize() override;
	void Update() override;
	void Draw() const override;

	void SetPlayer(Player* player) { player_ = player; }

private:

	Player* player_ = nullptr; // プレイヤーの参照

	bool isDisplay_ = false; // 表示状態

	const std::string_view text_ = "Aで調理場へ"; // 表示テキスト
	const LGF::Vector2 kBasePosition = { 1280.0f * 0.5f, 720.0f * 0.5f + 200.0f }; // 基準位置（画面中央）
};


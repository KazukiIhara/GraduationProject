#pragma once
#include "UI/BaseUI.h"
#include <string>

class Player;

class CookEndUI : public BaseUI
{
public:

	CookEndUI() = default;
	~CookEndUI() override = default;

	void Initialize() override;
	void Update() override;
	void Draw() const override;

	void SetPlayer(Player* player) { player_ = player; }

private:

	Player* player_ = nullptr; // プレイヤーの参照

	bool isDisplay_ = false; // 表示状態

	const std::string_view text_ = "Aで離れる"; // 表示テキスト
	const LGF::Vector2 kBasePosition = { 1280.0f * 0.9f, 720.0f * 0.95f }; // 基準位置（画面中央）	

};

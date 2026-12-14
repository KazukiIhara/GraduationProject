#pragma once
#include "BaseUI.h"

/// <summary>
/// インベントリのUI
/// - 具材の数を見れる -
/// </summary>
class InventoryUI : public BaseUI {
public:

	void Initialize() override;

	void Update() override;

	void Draw() const override;

private:

	std::string countText_;//文字
	const LGF::Vector2 kBasePosition = { 1100.0f , 720.0f * 0.5f }; // 基準位置
};


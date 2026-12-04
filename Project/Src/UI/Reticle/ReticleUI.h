#pragma once
#include "UI/BaseUI.h"
#include "LGF/LGF.h"

class Player;

class ReticleUI : public BaseUI
{
public:

	ReticleUI() = default;
	~ReticleUI() override = default;

	void Initialize() override;

	void Update() override;

	void Draw() const override;


	void SetPlayer(Player* player) { player_ = player; }

private:

	Player* player_ = nullptr; // プレイヤーの参照

	bool isDisplay_ = true; // Reticleの表示状態

	 // プレイヤーのレベル状態
};


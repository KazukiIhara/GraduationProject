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

	/// <summary>
	/// 攻撃可能な敵にRayが重なっているかを設定
	/// </summary>
	/// <param name="isLocked"></param>
	void SetAttackTargetLocked(bool isLocked) { isAttackTargetLocked_ = isLocked; }

private:

	Player* player_ = nullptr; // プレイヤーの参照

	bool isDisplay_ = true; // Reticleの表示状態

	bool isAttackTargetLocked_ = false; // 攻撃対象にRayがヒットしているか
	LGF::Vector4 reticleColor_ = LGF::Color::White; // レティクル描画色
};


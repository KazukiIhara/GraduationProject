#pragma once
#include "UI/BaseUI.h"
#include "LGF/Graphics/Model.h"

class JudgeResult : public BaseUI
{
public:

	JudgeResult();

	~JudgeResult() override;

	void Update() override;

	void Draw() const override;

	void Play();


private:

	// =========================================================
	// Constants
	// =========================================================

	// 中心のトランスフォーム
	const LGF::Vector3 kBasePosition = { 0.0f, -100.0f, 0.0f };
	const LGF::Vector3 kBaseRotation = { 0.0f, 0.0f, 0.0f, };

	// =========================================================
	// Member Variables
	// =========================================================

	// 審査ゾーンのモデル
	LGF::Model judgeZoneModel_{"../Assets/Models/judgeZone/JudgeZone.gltf"};

	// 審査員のモデル
	LGF::ModelAnimationPlayOptions optJudgeMan_;
	LGF::Model judgeManModel_{ "../Assets/Models/judgeman/normal/judgeman.gltf" }; // モデル
	LGF::ModelAnimator modelAnimatorJudgeMan_{ judgeManModel_ };


};


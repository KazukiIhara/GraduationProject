#include "JudgeResult.h"

#include "LGF/System.h"

using namespace LGF;

JudgeResult::JudgeResult()
{
	// 審査員のモデルの初期化
	modelAnimatorJudgeMan_.Play("Idle", optJudgeMan_);
}

JudgeResult::~JudgeResult()
{
}

void JudgeResult::Update()
{
	// 審査員のアニメーションの更新
	modelAnimatorJudgeMan_.Update((float)System::DeltaTime());
}

void JudgeResult::Draw() const
{
	// 審査ゾーンのモデルの描画
	if (judgeZoneModel_.IsValid()) {
		Matrix4x4 worldMatrix = Math::MakeAffineMatrix(
			{ 1.0f, 1.0f, 1.0f },
			Math::MakeQuaternion(kBaseRotation),
			kBasePosition
		);
		ModelDrawOptions options{};
		options.color = Color::White;
		judgeZoneModel_.Draw(worldMatrix, options);
	}
	// 審査員のモデルの描画
	if (judgeManModel_.IsValid()) {
		Matrix4x4 worldMatrix = Math::MakeAffineMatrix(
			{ 1.0f, 1.0f, 1.0f },
			Math::MakeQuaternion(kBaseRotation),
			kBasePosition
		);
		ModelDrawOptions options{};
		options.color = Color::White;
		judgeManModel_.Draw(worldMatrix, modelAnimatorJudgeMan_, options);
	}
}

void JudgeResult::Play()
{
}

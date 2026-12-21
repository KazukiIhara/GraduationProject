#include "Deer.h"
#include "Collision/CollisionManager.h"

using namespace LGF;

void Deer::Move() {
	//炒飯との位置関係
	LGF::Vector3 differenceCharHan = chaHanPosition_ - position_;//ターゲットと現在位置の差分ベクトル
	//進む
	const float moveSpeed = moveSpeed_ * kMoveSpeedScale_;
	position_ += LGF::Math::Normalize(differenceCharHan) * moveSpeed * (float)LGF::System::DeltaTime();//ベクトル正規化、スピードに合わせ移動
	//向き
	rotate_.y = std::atan2(differenceCharHan.x, differenceCharHan.z);
}

void Deer::Attack(Target target) {

	if (IsAnticipationTime(target, 2.0f) || isAttack_) {

		ChangeAnimation("Attack");//攻撃アニメーション発動

		attackTime_ += (float)System::DeltaTime();

		if (attackTime_ >= kAttackTimeMax_) {
			//攻撃終了
			attackTime_ = 0.0f;
			AttackFinishCommon();
			ChangeAnimation("Walk");//歩くアニメーションに戻る
		}
		else if (attackTime_ >= 0.5f) {
			//攻撃 噛みつく
			attackPoint_ = position_ + LGF::Math::Normalize(bitePoint_) * attackRadius_;//一歩先を攻撃
		}
	}
	else {
		//予備動作

		//噛みつく(bite)場所を受け取る
		switch (target)
		{
		case charhan:
			bitePoint_ = chaHanPosition_ - position_;
			break;
		case player:
			bitePoint_ = playerPosition_ - position_;
			break;
		default:
			break;
		}
	}
}
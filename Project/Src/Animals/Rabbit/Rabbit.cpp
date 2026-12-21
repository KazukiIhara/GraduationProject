#include "Rabbit.h"
#include "AppMath/AppMath.h"
#include "Collision/CollisionManager.h"

using namespace LGF;

void Rabbit::Move() {
	jumpDelayTimer_ += (float)LGF::System::DeltaTime();
	if (jumpDelayTimer_ <= kJumpDelayTimeFinish_) {
		return;
	}

	//炒飯との位置関係
	LGF::Vector3 differenceCharHan = chaHanPosition_ - position_;//ターゲットと現在位置の差分ベクトル
	
	if (jumpTimer_ <= 0.0f) {
		position_.y = kGroundPos_;
		startPoint = position_;
		const float jumpDistance = moveSpeed_ * kMoveSpeedScale_;
		endPoint = startPoint + Math::Normalize(differenceCharHan) * jumpDistance;
		halfPoint = AppMath::Lerp(startPoint, endPoint, 0.5f);
		halfPoint.y = kJumpCurvePointY_;
		animator_.Play("Walk");
	}
	jumpTimer_ += (float)LGF::System::DeltaTime();

	Vector3 p0p1 = AppMath::Lerp(startPoint, halfPoint, jumpTimer_);	
	Vector3 p1p2 = AppMath::Lerp(halfPoint, endPoint, jumpTimer_);
		
	//進む
	position_ = AppMath::Lerp(p0p1, p1p2, jumpTimer_);//ベクトル正規化、スピードに合わせ移動
	
	//向き
	rotate_.y = std::atan2(differenceCharHan.x, differenceCharHan.z);

	if (jumpTimer_ >= kJumpTimeFinish_) {
		jumpTimer_ = 0.0f;
		jumpDelayTimer_ = 0.0f;
		animator_.Play("Walk");//初期位置に戻す
		animator_.Stop();//停止
	}
}

void Rabbit::Attack(Target target) {
	if (IsAnticipationTime(target, 2.0f) || isAttack_) {
		LGF::Vector3 difference;
		switch (target)
		{
		case charhan:
			difference = chaHanPosition_ - position_;//炒飯を狙う
			break;
		case player:
			difference = playerPosition_ - position_;//プレイヤーを狙う
			break;
		default:
			break;
		}
		//攻撃 キック
		if (jumpTimer_ <= 0.0f && !isAttackBack_) {
			startPoint = position_;
			halfPoint = position_ + Math::Normalize(difference) * attackRadius_ * 0.5f;//最大リーチの半分
			halfPoint.y = kJumpCurvePointY_;//上に飛ぶ
			endPoint = position_ + Math::Normalize(difference) * attackRadius_;
			animator_.Play("Walk");
		}

		jumpTimer_ += (float)LGF::System::DeltaTime();
		Vector3 p0p1;
		Vector3 p1p2;

		if (isAttackBack_) {
			p0p1 = AppMath::Lerp(endPoint, halfPoint, jumpTimer_);
			p1p2 = AppMath::Lerp(halfPoint, startPoint, jumpTimer_);
		}
		else {
			p0p1 = AppMath::Lerp(startPoint, halfPoint, jumpTimer_);
			p1p2 = AppMath::Lerp(halfPoint, endPoint, jumpTimer_);
		}

		position_ = AppMath::Lerp(p0p1, p1p2, jumpTimer_);//ベクトル正規化、スピードに合わせ移動
		attackPoint_ = position_;

		if (jumpTimer_ >= kJumpTimeFinish_) {
			if (isAttackBack_) {
				jumpTimer_ = 0.0f;
				jumpDelayTimer_ = 0.0f;
				isAttackBack_ = false;
				AttackFinishCommon();//攻撃終了
			}
			else {
				jumpTimer_ = 0.0f;
				isAttackBack_ = true;
			}
		}
	}
	else {
		jumpTimer_ = 0.0f;
		position_.y = kGroundPos_;
		if (animator_.IsPlaying()) {
			animator_.Play("Walk");
		}
		animator_.Stop();
	}
}
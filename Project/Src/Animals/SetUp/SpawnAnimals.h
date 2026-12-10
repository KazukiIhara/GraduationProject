#pragma once
#include <vector>
#include "Animals/Base/BaseAnimal.h"
#include "LGF/Input.h"

#include "Animals/Rabbit/Rabbit.h"
#include "Animals/Deer/Deer.h"
#include "Animals/Boar/Boar.h"

/// <summary>
/// 動物を召喚する
/// </summary>
class SpawnAnimals {
public:

	/// <summary>
	/// 更新処理
	/// </summary>
	void Update(const LGF::Vector3& playerPosition, const LGF::Vector3& charHanPosition = LGF::Vector3{0,2.0f,0}, bool allowDebugDamage = true);

	/// <summary>
	/// 描画処理
	/// </summary>
	void Draw();

	/// <summary>
	/// 召喚処理(debug)
	/// </summary>
	void BornAnimalsDebug();

	/// <summary>
	/// 指定コライダーハンドルを持つ動物にダメージを与える
	/// </summary>
	/// <param name="hitCollider"></param>
	/// <returns></returns>
	bool DamageAnimalByCollider(LGF::Collision::ColliderHandle hitCollider);

	/// <summary>
	/// コライダーが生きている動物に紐づいているかを確認（レティクルの色変更用）
	/// </summary>
	/// <param name="collider"></param>
	/// <returns></returns>
	bool IsValidAnimalCollider(LGF::Collision::ColliderHandle collider) const;

	const std::list<std::unique_ptr<BaseAnimal>>& GetAnimals() const { return animals_; }

	/// <summary>
	/// 動物が死亡アニメーション後に消滅した瞬間のコールバックを設定
	/// </summary>
	void SetOnAnimalDisappear(std::function<void(const LGF::Vector3&)> callback) {
		onAnimalDisappear_ = std::move(callback);
	}

private:

	/// <summary>
	/// 召喚処理
	/// </summary>
	void BornAnimals();
	
	void RandomAnimalsClass(int a, std::random_device& device);

private:

	/// <summary>
	/// 動物たちの番号
	/// </summary>
	enum AnimalLevel {
		rabbit,   //兎
		deer,     //鹿
		boar      //猪
	};

	struct AnimalData {
		std::string name;
		std::function<std::unique_ptr<BaseAnimal>()> animalClass;
	};

	std::unordered_map<int, AnimalData> animalData_ = {
		{ AnimalLevel::rabbit, AnimalData{ "Rabbit", []() { return std::make_unique<Rabbit>(); } } },
		{ AnimalLevel::deer, AnimalData{ "Deer", []() { return std::make_unique<Deer>(); } } },
		{ AnimalLevel::boar, AnimalData{ "Boar", []() { return std::make_unique<Boar>(); } } },
	};

	//動物たちクラス
	std::list<std::unique_ptr<BaseAnimal>> animals_;

	int charhanLevel_ = 2;//レベルごとに登場する動物が変化

	const uint32_t kMaxAnimalSpawn_ = 3;//動物最大配置数
	const float kAnimalSpawnInterval_ = 10.0f; // 自動召喚の間隔（秒）
	float spawnTimer_ = 0.0f;
	

	//デバッグ版処理(任意に敵を召喚できる処理)
	bool isDebug = false;

	// 召喚する位置
	const float kSpawnBesidePos_ = 50.0f; //横幅
	const float kSpawnPerspectivePos_ = 10.0f; //遠近幅

	// -- ↓ 試し　プレイヤーできたら消す --

	float playerArea_ = 5.0f;//プレイヤーの間合い
	float charHanArea_ = 5.0f;//炒飯の間合い

	// 動物消滅時の通知コールバック
	std::function<void(const LGF::Vector3&)> onAnimalDisappear_;
};


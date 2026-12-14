#include "SpawnAnimals.h"
#include "LGF/System.h"
#include <random>

#include <imgui.h>
#include <memory>

void SpawnAnimals::Update(const LGF::Vector3& playerPosition, const LGF::Vector3& charHanPosition, bool allowDebugDamage) {

#ifdef _DEBUG

	isDebug = true;

#endif // _DEBUG

	if (!isDebug) {
		BornAnimals();
	}

	for (auto& animal : animals_) {
		animal->SetCharHanPosition(charHanPosition);
		animal->SetPlayerPosition(playerPosition);
		if (allowDebugDamage && LGF::Key::Space.Press()) {
			animal->Damage();// とりあえずspaceでダメージを食らう判定をとっている
		}
		animal->Update();
	}

	animals_.remove_if([this](std::unique_ptr<BaseAnimal>& animal) {
		if (animal->IsDelete()) {
			if (onAnimalDisappear_) {
				onAnimalDisappear_(animal->GetPosition());
			}
			return true;
		}
		return false; 
	});
}

void SpawnAnimals::Draw() {
	//動物敵 描画処理
	for (auto& animal : animals_) {
		animal->Draw();
	}
}

void SpawnAnimals::BornAnimals() {
	//定員オーバー
	if (animals_.size() >= kMaxAnimalSpawn_) {
		return;
	}

	spawnTimer_ += static_cast<float>(LGF::System::DeltaTime());
	if (spawnTimer_ < kAnimalSpawnInterval_) {
		return;
	}
	spawnTimer_ = 0.0f;

	std::random_device device;
	std::uniform_int_distribution<int> distLevel(0, charhanLevel_);
	
	RandomAnimalsClass(distLevel(device),device);
}

void SpawnAnimals::BornAnimalsDebug() {

#ifdef _DEBUG
	std::unique_ptr<BaseAnimal> newAnimal_Debug;
	std::random_device device_Debug;

	if (ImGui::Begin("SpawnAnimals Debug")) {
		ImGui::BeginDisabled(animals_.size() >= kMaxAnimalSpawn_);
		if (ImGui::Button("Rabbit Spawn")) {
			RandomAnimalsClass(AnimalLevel::rabbit,device_Debug);
		}
		if (ImGui::Button("Deer Spawn")) {
			RandomAnimalsClass(AnimalLevel::deer, device_Debug);
		}
		if (ImGui::Button("Boar Spawn")) {
			RandomAnimalsClass(AnimalLevel::boar, device_Debug);
		}
		ImGui::EndDisabled();
	}
	ImGui::End();
#endif // _DEBUG
}

bool SpawnAnimals::DamageAnimalByCollider(LGF::Collision::ColliderHandle hitCollider) { 
	if (!hitCollider.IsValid()) {
		return false;
	}

	for (auto& animal : animals_) {
		if (!animal || animal->IsDelete()) {
			continue;
		}
		if (animal->GetBodyColliderHandle() == hitCollider) {
			animal->Damage();
			return true;
		}
	}

	return false;
}

bool SpawnAnimals::IsValidAnimalCollider(LGF::Collision::ColliderHandle collider) const { 
	if (!collider.IsValid()) {
		return false;
	}
	for (const auto& animal : animals_) {
		if (!animal || animal->IsDelete() || animal->IsDead()) {
			continue;
		}
		if (animal->GetBodyColliderHandle() == collider) {
			return true;
		}
	}
	return false;
}

void SpawnAnimals::RandomAnimalsClass(int level, std::random_device& device) {
	//動物の種類
	std::unique_ptr<BaseAnimal> newAnimal = animalData_[level].animalClass();

	std::uniform_real_distribution<float> distBesidePos(-kSpawnBesidePos_, kSpawnBesidePos_);//横幅(左右)
	std::uniform_real_distribution<float> distPerspectivePos(-kSpawnPerspectivePos_, kSpawnPerspectivePos_);//(前後)
	std::uniform_int_distribution<int> distSpawn(0, 3);//召喚場所(0:前、1:左、2:右、3:後)

	float positionX = 0.0f;
	float positionZ = 0.0f;
	if (distSpawn(device) == 1) {
		positionX = -kSpawnBesidePos_ + distPerspectivePos(device);
		positionZ = distBesidePos(device);
	}
	else if (distSpawn(device) == 2) {
		positionX = kSpawnBesidePos_ + distPerspectivePos(device);
		positionZ = distBesidePos(device);
	}
	else if (distSpawn(device) == 3) {
		positionX = distBesidePos(device);
		positionZ = -kSpawnBesidePos_ + distPerspectivePos(device);
	}
	else {
		positionX = distBesidePos(device);
		positionZ = kSpawnBesidePos_ + distPerspectivePos(device);
	}

	newAnimal->Init(animalData_[level].name ,{ positionX,2.0f,positionZ });
	animals_.push_back(std::move(newAnimal));
}

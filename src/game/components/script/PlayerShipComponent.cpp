// PlayerShipComponent.cpp
module;


module StarSurvivor.Components.PlayerShipComponent;
import Framework.Platform;
import GameFramework;
import GameFramework.Screen;
import Logger;

import StarSurvivor.Systems.StorySystem;
import StarSurvivor.Systems.Story.StoryManager;
import StarSurvivor.Systems.Magic.MagicManager;
import StarSurvivor.Systems.AudioSystem;
import StarSurvivor.AssetIds;
import StarSurvivor.Systems.Tools.BulletFactory;
import StarSurvivor.Balance;
import GameFramework.Components.TransformComponent;
import GameFramework.Components.SpriteComponent;
import GameFramework.Components.PhysicsComponent;
import StarSurvivor.Components.WeaponComponent;
import StarSurvivor.Components.DroneAIScriptComponent;

// PlayerShipComponent definitions

PlayerShipComponent::~PlayerShipComponent() {
    // 取消按键订阅（组件销毁后 InputSystem 回调不得再访问 this）
    // 注意：退出时 Coordinator 单例可能已析构（static 析构顺序），此时不可访问 ECS
    if (keyPressSubID && ECS::Coordinator::IsAlive()) {
        if (auto inputSystem = ECS::GetCoordinator().GetSystemManager().GetSystem<InputSystem>()) {
            inputSystem->UnsubscribeKeyPressEvent(keyPressSubID);
        }
    }
    keyPressSubID = 0;
}

void PlayerShipComponent::Start() {
    LogInfo("Player Script Start Running.");
    transform = GetComponent<TransformComponent>();
    sprite = GetComponent<SpriteComponent>();
    physics = GetComponent<PhysicsComponent>();
    collision = GetComponent<CollisionComponent>();
    health = GetComponent<PropertyComponent>();

    if (collision) {
        collision->onCollisionEnter = [this](ECS::EntityID other) { OnCollision(other); };
    }

    // 初始化音效组件（经 AudioSystem 按资产 ID 动态加载，路径集中在 manifest）
    if (auto audioSystem = ECS::GetCoordinator().GetSystemManager().GetSystem<AudioSystem>()) {
        shootSound = audioSystem->CreateSoundEffectByAsset(AssetSoundPlayerShoot);
        damageSound = audioSystem->CreateSoundEffectByAsset(AssetSoundPlayerDamage);
        deathSound = audioSystem->CreateSoundEffectByAsset(AssetSoundPlayerDeath);
        specialSound = audioSystem->CreateSoundEffectByAsset(AssetSoundPlayerSpecial);
        magicSound = audioSystem->CreateSoundEffectByAsset(AssetSoundPlayerMagic);
    }

    // 设置音效音量
    shootSound->SetVolume(0.5f);
    damageSound->SetVolume(0.7f);
    deathSound->SetVolume(1.0f);
    specialSound->SetVolume(0.8f);
    magicSound->SetVolume(0.8f);

    // 使用默认配置值
    moveSpeed = 300.0f;
    fireRate = 3.0f;
    dashPower = 500.0f;
    specialCooldownTime = 10.0f;

    // 订阅输入事件（保存注册 ID，析构时取消，防止悬挂 this）
    auto inputSystem = ECS::GetCoordinator().GetSystemManager().GetSystem<InputSystem>();
    if (inputSystem) {
        // 订阅按键按下事件
        keyPressSubID = inputSystem->SubscribeToKeyPressEvent([this](int keyCode, bool pressed) {
            if (pressed) {
                if (keyCode == 'F' && canUseSpecial) {
                    UseSpecialAbility();
                } else if (keyCode == 'G' && canUseMagic) {
                    UseMagicAbility(currentMagicType);
                }
            }
        });
    }

    lastShotTime = 0;
    specialCooldown = 0;
    magicCooldown = 0;
}

void PlayerShipComponent::Update(float deltaTime) {
    if (!transform) return;

    lastShotTime += deltaTime;
    if (specialCooldown > 0) specialCooldown -= deltaTime;
    if (magicCooldown > 0) magicCooldown -= deltaTime;

    HandleMovement(deltaTime);

    // 检测技能按键
    auto inputSystem = ECS::GetCoordinator().GetSystemManager().GetSystem<InputSystem>();
    if (inputSystem) {
        if (inputSystem->GetKey('F') && canUseSpecial) {
            UseSpecialAbility();
        }
        if (inputSystem->GetKey('G') && canUseMagic) {
            UseMagicAbility(currentMagicType);
        }
    }

    if (health && health->HasProperty(PropertyType::Health) && health->GetCurrentValue(PropertyType::Health) > 0) {
        if (canShoot && lastShotTime >= 1.0f / fireRate) {
            LogInfo("Player Ship Shooting.");
            Shoot();
            lastShotTime = 0;
        }
    }

    if (specialCooldown <= 0) canUseSpecial = true;
    if (magicCooldown <= 0) canUseMagic = true;

    if (invincibleTime > 0) {
        invincibleTime -= deltaTime;
        if (invincibleTime <= 0 && sprite) {
            // 恢复玩家外观：先尝试重建贴图（AssetPlayer）；贴图不可用时回退纯色（normalColor）
            sprite->SetAsset(AssetPlayer);
            if (!sprite->GetResource() || !sprite->GetResource()->IsLoaded()) {
                sprite->SetColor(normalColor);
            } else {
                sprite->ClearColor();
            }
        }
    }

    // 从StorySystem获取魔法体系等级，更新魔法属性
    auto& magicManager = MagicManager::GetInstance();
    auto magicSystem = magicManager.GetMagicSystem(currentMagicType);
    if (magicSystem) {
        // 根据魔法体系等级更新魔法属性
        magicPower = 1.0f + (magicSystem->level - 1) * 0.1f;
        magicCooldownReduction = (magicSystem->level - 1) * 0.05f;
        magicCostReduction = (magicSystem->level - 1) * 0.05f;
    }
}

void PlayerShipComponent::HandleMovement(float deltaTime) {
    auto inputSystem = ECS::GetCoordinator().GetSystemManager().GetSystem<InputSystem>();
    if (!inputSystem || !transform) return;

    float moveSpeedTrue = moveSpeed * speedMultiplier;

    float moveX = 0, moveY = 0, rotate = 0;
    if (inputSystem->GetKey('W') || inputSystem->GetKey(VK_UP)) moveY -= 1;
    if (inputSystem->GetKey('S') || inputSystem->GetKey(VK_DOWN)) moveY += 1;
    if (inputSystem->GetKey('A') || inputSystem->GetKey(VK_LEFT)) moveX -= 1;
    if (inputSystem->GetKey('D') || inputSystem->GetKey(VK_RIGHT)) moveX += 1;
    if (inputSystem->GetKey('E') || inputSystem->GetKey(VK_OEM_COMMA)) rotate -= 1;
    if (inputSystem->GetKey('R') || inputSystem->GetKey(VK_OEM_PERIOD)) rotate += 1;

    if (useMouseControl) {
        auto mousePos = inputSystem->GetMousePosition();
        const auto screenSize = Screen::GetScreenSize();
        PointF screenCenter(screenSize.width / 2.0f, screenSize.height / 2.0f);
        PointF direction(mousePos.x - screenCenter.x, mousePos.y - screenCenter.y);
        float maxDistance = 200.0f;
        float distance = sqrt(direction.x * direction.x + direction.y * direction.y);
        if (distance > maxDistance) { direction.x = (direction.x / distance) * maxDistance; direction.y = (direction.y / distance) * maxDistance; }
        transform->SetPosition({screenCenter.x + direction.x, screenCenter.y + direction.y});
    } else {
        float rad = transform->rotation * 3.141592f / 180.0f ;
        if (physics) physics->SetVelocity(moveX * moveSpeedTrue * std::cos(rad) - moveY * moveSpeedTrue * std::sin(rad), 
        moveX * moveSpeedTrue * std::sin(rad) + moveY * moveSpeedTrue * std::cos(rad)
        ), 
            physics->SetAngularVelocity(rotate * 180.0f);
        else transform->Translate(moveX * moveSpeedTrue * deltaTime, moveY * moveSpeedTrue * deltaTime);
    }

    canShoot = inputSystem->GetMouseButton(0) || inputSystem->GetKey(VK_SPACE);
}

void PlayerShipComponent::Shoot() {
    if (!transform) return;
    PointF pos = transform->GetScreenPosition();
    for (auto& weapon : weapons) if (weapon->CanShoot()) weapon->Shoot(pos, transform->rotation - 90);
    
    // 播放射击音效
    if (shootSound) shootSound->PlayOneShot();
}

void PlayerShipComponent::UseSpecialAbility() {
    if (!canUseSpecial || specialCooldown > 0) return;
    switch (shipType) {
        case ShipType::Guardian:
            invincibleTime = 3.0f; if (sprite) sprite->SetColor(ColorF::FromRGB(0,255,255,0.7f)); break;
        case ShipType::Ranger:
            if (physics) physics->ApplyImpulse(dashPower * 10, 0); break;
        case ShipType::Fortress:
            SummonDrone(); break;
        default: break;
    }
    specialCooldown = specialCooldownTime; //canUseSpecial = false;
    
    // 播放特殊能力音效
    if (specialSound) specialSound->PlayOneShot();
}

void PlayerShipComponent::OnCollision(ECS::EntityID other) {
    if (invincibleTime > 0) return;
    GameObject otherObj(other);
    if (otherObj.HasComponent<EnemyComponent>()) TakeDamage(10);
    if (otherObj.HasComponent<BulletComponent>()) {
        auto bullet = otherObj.GetComponent<BulletComponent>(); if (bullet && !bullet->friendly) TakeDamage(bullet->damage);
    }
}

void PlayerShipComponent::TakeDamage(float amount, BulletComponent::DamageType damageType) {
    if (!health || invincibleTime > 0 || !health->HasProperty(PropertyType::Health)) return;
    
    // 检查魔法组件
    auto magicComponent = ECS::GetCoordinator().GetComponent<MagicComponent>(entityID);
    float finalDamage = amount;
    
    // 应用魔法抗性
    if (magicComponent && (damageType == BulletComponent::DamageType::Magic ||
                          damageType == BulletComponent::DamageType::Fire ||
                          damageType == BulletComponent::DamageType::Ice ||
                          damageType == BulletComponent::DamageType::Lightning ||
                          damageType == BulletComponent::DamageType::Shadow ||
                          damageType == BulletComponent::DamageType::Light)) {
        finalDamage *= (1.0f - magicComponent->magicResistance * 0.01f);
    }
    
    // 应用护盾
    if (magicComponent && magicComponent->hasShield) {
        if (magicComponent->shieldStrength >= finalDamage) {
            magicComponent->shieldStrength -= finalDamage;
            finalDamage = 0.0f;
        } else {
            finalDamage -= magicComponent->shieldStrength;
            magicComponent->RemoveShield();
        }
    }
    
    // 应用剩余伤害
    if (finalDamage > 0) {
        health->ModifyCurrentValue(PropertyType::Health, -finalDamage);
        if (health->GetCurrentValue(PropertyType::Health) <= 0) {
            Die();
        }
        else { if (sprite) sprite->SetColor(ColorF::FromRGB(255,0,0,0.5f)); invincibleTime = 0.5f; }
        LogTrace("Player Health:" + std::to_string(health->GetCurrentValue(PropertyType::Health)));
        
        // 播放受伤害音效
        if (damageSound) damageSound->PlayOneShot();
    }
}

void PlayerShipComponent::TakeDamage(float amount) {
    TakeDamage(amount, BulletComponent::DamageType::Physical);
}

void PlayerShipComponent::AddWeapon(const std::shared_ptr<WeaponComponent>& weapon) { weapons.push_back(weapon); }

//void PlayerShipComponent::AddAbility(const SpecialAbility& ability) { abilities.push_back(ability); }

void PlayerShipComponent::SummonDrone() {
    auto& coordinator = ECS::GetCoordinator();
    if (!transform) return;
    
    // 创建无人机实体
    auto droneEntity = coordinator.CreateEntity().lock();
    auto droneID = droneEntity->GetID();

    // 添加变换组件（组件必须经 Coordinator::AddComponent 添加，否则实体不被系统匹配：不渲染/不物理/脚本不更新）
    auto droneTransform = coordinator.AddComponent<TransformComponent>(droneID);
    if (droneTransform) {
        // 设置无人机位置为玩家位置
        droneTransform->position = transform->position;
        droneTransform->scale = {0.5f, 0.5f};
    }

    // 添加精灵组件
    auto droneSprite = coordinator.AddComponent<SpriteComponent>(droneID);
    if (droneSprite) {
        droneSprite->SetColor(ColorF::FromRGB(100, 100, 200));
        droneSprite->SetSize(20,20);
    }

    // 添加物理组件
    auto dronePhysics = coordinator.AddComponent<PhysicsComponent>(droneID);
    if (dronePhysics) {
        dronePhysics->mass = 1.0f;
        dronePhysics->drag = 0.1f;
    }

    // 添加武器组件
    auto droneWeapon = coordinator.AddComponent<WeaponComponent>(droneID);
    if (droneWeapon) {
        droneWeapon->damage = 5.0f;
        droneWeapon->fireRate = 40.0f;
        droneWeapon->bulletSpeed = 500.0f;
        droneWeapon->cooldown = 0.0f;
        droneWeapon->weaponType = WeaponComponent::WeaponType::HomingLaser;
    }

    // 添加无人机AI组件
    auto droneAI = coordinator.AddComponent<DroneAIComponent>(droneID);
    
    // 保存无人机实体到列表
    drones.push_back(droneEntity);

    // 清理已失效的无人机引用（玩家重开/实体销毁后 weak_ptr 失效，避免 lock() 返回空解引用崩溃）
    std::erase_if(drones, [](const std::weak_ptr<ECS::Entity>& wp) { return wp.expired(); });

    // 设置无人机角度
    auto droneNumber = drones.size();
    for(int i=0;i<droneNumber;i++)
    {
        auto drone = drones[i].lock();
        if (!drone) continue; // 防御：仍可能失效（正常清理后不会发生）
        auto droneAI = drone->GetComponent<DroneAIComponent>();
        if (!droneAI) continue;
        droneAI -> angleFollow = i * 360.0f / static_cast<float>(droneNumber);
    }

    droneAI -> entity = droneEntity;
    droneAI -> Start();

    //LogInfo("Drone summoned! id=" + std::to_string(droneEntity->GetID()) +
    //    " pos=(" + std::to_string(transform->position.x) + "," + std::to_string(transform->position.y) + ")" +
    //    " scale=(" + std::to_string(droneTransform->scale.x) + "," + std::to_string(droneTransform->scale.y) + ")");
}

void PlayerShipComponent::UseMagicAbility(MagicSystem::MagicType magicType) {
    if (!canUseMagic || magicCooldown > 0) return;

    auto magicSystem = MagicManager::GetInstance().GetMagicSystem(magicType);
    if (!magicSystem) return;
    
    // 根据魔法类型使用不同的魔法能力
    auto scene = GetGameApplication().GetCurrentScene();
    float power = magicPower;  // 魔法等级加成系数

    switch (magicType) {
    case MagicSystem::MagicType::Elemental: {
        // 元素魔法：八方向范围伤害弹幕
        LogInfo("Using Elemental Magic!");
        if (scene && transform) {
            for (int i = 0; i < MagicElementalProjectiles; ++i) {
                float angle = i * (2.0f * 3.14159f / MagicElementalProjectiles);
                BulletFactory::CreateBulletByWeaponType(WeaponComponent::WeaponType::BasicLaser,
                    scene, transform->position, angle, MagicElementalDamage * power, true);
            }
        }
        break;
    }
    case MagicSystem::MagicType::SpaceTime:
        // 时空魔法：短暂无敌（减速敌人暂无实现，以无敌代替）
        LogInfo("Using Space-Time Magic!");
        invincibleTime = MagicInvincibleDuration;
        if (sprite) sprite->SetColor(ColorF::FromRGB(100, 200, 255));
        break;
    case MagicSystem::MagicType::LifeForce:
        // 生命魔法：治疗自己
        LogInfo("Using Life Force Magic!");
        if (health && health->HasProperty(PropertyType::Health)) {
            float healAmount = MagicHealAmount * power;
            health->ModifyCurrentValue(PropertyType::Health, healAmount);
            LogInfo("Healed for " + std::to_string(healAmount) + " HP");
        }
        break;
    case MagicSystem::MagicType::Arcane:
        // 奥术魔法：能量回充
        LogInfo("Using Arcane Magic!");
        if (health && health->HasProperty(PropertyType::Energy)) {
            health->ModifyCurrentValue(PropertyType::Energy, MagicArcaneEnergyRestore);
        }
        break;
    case MagicSystem::MagicType::Shadow:
        // 暗影魔法：高伤害直射弹（穿透防御）
        LogInfo("Using Shadow Magic!");
        if (scene && transform) {
            BulletFactory::CreateBulletByWeaponType(WeaponComponent::WeaponType::BasicLaser,
                scene, transform->position, transform->rotation, MagicShadowDamage * power, true);
        }
        break;
    case MagicSystem::MagicType::Light:
        // 光明魔法：净化负面效果（满血 + 短暂无敌）
        LogInfo("Using Light Magic!");
        if (health && health->HasProperty(PropertyType::Health)) {
            health->SetCurrentValue(PropertyType::Health, health->GetMaxValue(PropertyType::Health));
        }
        invincibleTime = MagicInvincibleDuration;
        if (sprite) sprite->SetColor(ColorF::FromRGB(255, 255, 200));
        break;
    default:
        break;
    }
    
    // 设置魔法冷却
    float adjustedCooldown = magicCooldownTime * (1.0f - magicCooldownReduction);
    magicCooldown = adjustedCooldown;
    canUseMagic = false;
    
    // 播放魔法能力音效
    if (magicSound) magicSound->PlayOneShot();
}

void PlayerShipComponent::SetMagicType(MagicSystem::MagicType type) {
    currentMagicType = type;
    //LogInfo("Magic type set to: " + MagicSystem::MagicTypeToString(type));
}
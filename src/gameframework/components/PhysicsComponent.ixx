export module GameFramework.Components.PhysicsComponent;

import std;

import Utils;

import Framework;
import GameFramework.Components.TransformComponent;

export class PhysicsComponent : public ECS::Component {
public:
    constexpr std::string GetName() const override { return "Physics"; }
    void Serialize(Json::JsonValue& out) const override {
        out.Set("velocityX", Json::JsonValue::MakeNumber(velocity.x));
        out.Set("velocityY", Json::JsonValue::MakeNumber(velocity.y));
        out.Set("angularVelocity", Json::JsonValue::MakeNumber(angularVelocity));
        out.Set("mass", Json::JsonValue::MakeNumber(mass));
        out.Set("drag", Json::JsonValue::MakeNumber(drag));
        out.Set("kinematic", Json::JsonValue::MakeBool(kinematic));
    }
    void Deserialize(const Json::JsonValue& in) override {
        velocity.x = (float)in.Get("velocityX").AsNumber();
        velocity.y = (float)in.Get("velocityY").AsNumber();
        angularVelocity = (float)in.Get("angularVelocity").AsNumber();
        mass = (float)in.Get("mass").AsNumber();
        drag = (float)in.Get("drag").AsNumber();
        kinematic = in.Get("kinematic").AsBool();
    }
    void Update(float deltaTime) {
        velocity.x += acceleration.x * deltaTime;
        velocity.y += acceleration.y * deltaTime;

        velocity.x *= (1.0f - drag);
        velocity.y *= (1.0f - drag);

        if (transform) {
            transform->Translate(velocity.x * deltaTime, velocity.y * deltaTime);
            transform->Rotate(angularVelocity * deltaTime);
        }
    }
    void ApplyForce(float forceX, float forceY) {
        acceleration.x += forceX / mass;
        acceleration.y += forceY / mass;
    }
    void ApplyImpulse(float impulseX, float impulseY) {
        velocity.x += impulseX / mass;
        velocity.y += impulseY / mass;
    }
    void SetAngularVelocity(float omega) { angularVelocity = omega; }
    void SetVelocity(float vx, float vy) { velocity.x = vx; velocity.y = vy; }
    void SetAcceleration(float ax, float ay) { acceleration.x = ax; acceleration.y = ay; }
    bool IsKinematic() const { return kinematic; }
    void SetKinematic(bool k) { this->kinematic = k; }

    PointF velocity = {0,0};
    PointF acceleration = {0,0};
    float angularVelocity = 0.0f;
    float mass = 1.0f;
    float drag = 0.1f;
    bool kinematic = false;

    observer_ptr<TransformComponent> transform = nullptr;
};

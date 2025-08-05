#ifndef ANIMATOR_H
#define ANIMATOR_H
#include"Animation.h"
#include <iostream>

class Animator
{
	public:
		Animator(std::vector<BoneInfo*> bones);
		void add_animation(std::string animationName, Animation* animation);
		void update_animation(float dt);
		void calculate_bone_transform(float currentTime, BoneInfo* boneInfo, const glm::mat4& parentTransform);
		void set_animation(std::string animationName);
		std::vector<glm::mat4> m_FinalBoneMatrices;
		std::vector<BoneInfo*> m_BoneInfo;
	private:
		std::map<std::string, Animation*> m_animations;
		std::string m_currentAnimation;
};

#endif // !ANIMATOR_H

#include"Animator.h"

int k = 0;
float m_CurrentTime = 0.0f;

Animator::Animator(std::vector<BoneInfo*> bones)
{
    m_BoneInfo = bones;
    m_FinalBoneMatrices.reserve(6);

    for (int i = 0; i < 6; i++)
        m_FinalBoneMatrices.push_back(glm::mat4(1.0f));
}

void Animator::add_animation(std::string animationName, Animation* animation)
{
	m_animations[animationName] = animation;
}

void Animator::update_animation(float dt)
{
    /*for (int i = 0; i < m_animations[m_currentAnimation]->m_frames[k]->translation.size(); i++)
    {
        glm::mat4 transform = glm::mat4(1.0f);
        transform = glm::scale(transform, m_animations[m_currentAnimation]->m_frames[k]->scale[i]);
        transform *= glm::mat4_cast(m_animations[m_currentAnimation]->m_frames[k]->rotation[i]);
        transform = glm::translate(transform, m_animations[m_currentAnimation]->m_frames[k]->translation[i]);

        glm::mat4 offset = m_BoneInfoMap[std::to_string(i)].offset;

        m_FinalBoneMatrices[i] = offset * transform;
    }

    m_CurrentTime += dt;

    float frameDuration = 1.0f / 30;
    if (m_CurrentTime >= frameDuration)
    {
        m_CurrentTime = 0.0f;

        k++;s
        if (k >= m_animations[m_currentAnimation]->m_frames.size())
            k = 0;
    }*/

    calculate_bone_transform(dt, m_BoneInfo[0], glm::mat4(1.0f));
}

void Animator::calculate_bone_transform(float deltaTime, BoneInfo* boneInfo, const glm::mat4& parentTransform)
{
    const std::string& nodeName = boneInfo->boneName;
    glm::mat4 nodeTransform = boneInfo->offset;
    Bone* Bone = m_animations[m_currentAnimation]->m_bones[boneInfo->id];

    if (Bone)
    {
        Bone->update(deltaTime);
        nodeTransform = Bone->get_local_transform();
    }

    m_FinalBoneMatrices[boneInfo->id] = parentTransform * nodeTransform;

    //needed the global inverse... fixed sizing issues
    // m_FinalBoneMatrices[index] = m_CurrentAnimation->get_global_inverse() * globalTransformation * boneInfoMap[nodeName].offset;

    for (int i = 0; i < boneInfo->children.size(); i++)
        calculate_bone_transform(deltaTime, boneInfo->children[i], m_FinalBoneMatrices[boneInfo->id]);
}

void Animator::set_animation(std::string animationName)
{
	m_currentAnimation = animationName;
}
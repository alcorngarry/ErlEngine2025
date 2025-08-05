#ifndef MODEL_H
#define MODEL_H
#include<glm/glm.hpp>
#include<glm/ext/matrix_transform.hpp>
#include<glm/gtc/type_ptr.hpp>
#include<assimp/Importer.hpp>
#include<assimp/scene.h>
#include<assimp/postprocess.h>
#include<stb_image/stb_image.h>
#include<map>
#include<string>
#include"animation/BoneInfo.h"
#include"animation/Bone.h"
#include"animation/Animation.h"
#include"animation/Animator.h"
#include"Mesh.h"
#include<math/ErlMath.h>

class Model
{
	struct Material {
		glm::vec3 ambient;
		glm::vec3 diffuse;
		glm::vec3 specular;
		float shininess;
	};

	public:
		std::vector<Texture> textures_loaded;
		std::vector<Mesh*> meshes;
		Material mat;
		std::string directory;
		std::string fileName;
		bool gammaCorrection;

		Model() = default;
		Model(char* path);

		void draw(Shader& shader);
		void draw(Shader& shader, glm::mat4 modelMat);
		unsigned int texture_from_file(const char* path, const std::string& directory, bool gamma);
		glm::vec3 getMinAABB() const;
		glm::vec3 getMaxAABB() const;
		Animator* m_animator;
		std::vector<BoneInfo*> m_BoneInfo;
	private:
		glm::vec3 minAABB;
		glm::vec3 maxAABB;
		void loadModel(std::string path);
		glm::vec3 string_to_vec3(const std::string& csvString);
		glm::vec2 string_to_vec2(const std::string& csvString);
		glm::mat4 string_to_mat4(const std::string& line);
		glm::quat string_to_quat(const std::string& line);
		std::vector<unsigned int> string_to_unsigned_int_array(const std::string& csvString);
		void load_model(std::string path);
		void processNode(aiNode* node, const aiScene* scene);
		Mesh* processMesh(aiMesh* mesh, const aiScene* scene);
		std::vector<Texture> loadMaterialTextures(aiMaterial* mat, aiTextureType type, std::string typeName);
		void set_vertex_bone_data(Vertex& vertex, int boneID, float weight);
};

#endif 
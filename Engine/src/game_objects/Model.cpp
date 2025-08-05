#include "Model.h"

Animation* animation;

Model::Model(char* path)
{
	stbi_set_flip_vertically_on_load(false);
	
	std::string d = path;
	if (d.substr(d.size() - 4, 4) == "erlo")
	{
		load_model(path);
	}
	else {
		loadModel(path);
	}
}

void Model::draw(Shader& shader)
{
	shader.setVec3("material.ambient", mat.ambient);
	shader.setVec3("material.diffuse", mat.diffuse);
	shader.setVec3("material.specular", mat.specular);
	shader.setFloat("material.shininess", mat.shininess);

	for (unsigned int i = 0; i < meshes.size(); i++)
	{
		meshes[i]->draw(shader);
	}
}

void Model::draw(Shader& shader, glm::mat4 modelMat)
{
	/*shader.setVec3("material.ambient", mat.ambient);
	shader.setVec3("material.diffuse", mat.diffuse);
	shader.setVec3("material.specular", mat.specular);
	shader.setFloat("material.shininess", mat.shininess);*/

	for (unsigned int i = 0; i < meshes.size(); i++)
	{
		shader.setMat4("model", modelMat * m_animator->m_FinalBoneMatrices[meshes[i]->boneId]);
		meshes[i]->draw(shader);
	}
}

void Model::loadModel(std::string path)
{
	Assimp::Importer importer;

	const aiScene* scene = importer.ReadFile(path, aiProcess_Triangulate | aiProcess_GenSmoothNormals | aiProcess_FlipUVs | aiProcess_CalcTangentSpace | aiProcess_GenBoundingBoxes);

	if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode)
	{
		std::cout << "Error getting scene" << std::endl;
	}

	directory = path.substr(0, path.find_last_of('/'));
	fileName = path.substr(path.find_last_of('/') + 1, path.size());
		
	std::cout << path << std::endl;

	if (scene != NULL)
	{
		processNode(scene->mRootNode, scene);
	}
	else {
		std::cout << "Null Scene" << std::endl;
	}
}

void Model::load_model(std::string path)
{
	maxAABB = glm::vec3(std::numeric_limits<float>::lowest());
	minAABB = glm::vec3(std::numeric_limits<float>::max());
	animation = new Animation(this);
	

	std::ifstream file(path);
	std::string line;
	std::vector<glm::vec3> vertices;
	std::vector<glm::vec3> normals;
	std::vector<glm::vec2> textureCoords;
	std::vector<Vertex> vertices1;
	std::vector<Texture> textures;

	directory = path.substr(0, path.find_last_of('/'));
	fileName = path.substr(path.find_last_of('/') + 1);

	std::getline(file, line);
	std::string animationName = line.substr(18);
	std::getline(file, line);
	int frames = std::stoi(line.substr(20));
	std::getline(file, line);
	int numberOfMeshes = std::stoi(line.substr(20));

	for (int i = 0; i < numberOfMeshes; i++)
	{
		int id, parentId;
		glm::mat4 offset;
		std::string boneName;

		std::getline(file, line);
		if (line.substr(0, 3) == "-bn")
		{
			id = i;
			boneName = line.substr(4);
		}
		else {
			std::cout << "Error reading the bone name" << std::endl;
		}
		std::getline(file, line);
		if (line.substr(0, 3) == "-pi")
		{
			parentId = std::stoi(line.substr(3));
		}
		else {
			std::cout << "Error reading the parent index" << std::endl;
		}
		std::getline(file, line);
		if (line.substr(0, 3) == "-of")
		{
			offset = string_to_mat4(line.substr(3));
		}
		else {
			std::cout << "Error reading the offset matrix" << std::endl;
		}

		BoneInfo* newBoneInfo = new BoneInfo{ id, parentId, {}, boneName, offset };
		m_BoneInfo.push_back(newBoneInfo);

		if (newBoneInfo->parentId != -1)
		{
			m_BoneInfo[newBoneInfo->parentId]->children.push_back(newBoneInfo);
		}

		animation->m_bones.push_back(new Bone(newBoneInfo->boneName, i));
	}

	//get first mesh header
	std::getline(file, line);

	for(int i = 0; i < numberOfMeshes; i++)
	{
		while (std::getline(file, line))
		{
			if (line.substr(0, 2) == "-v")
			{
				glm::vec3 vertex = string_to_vec3(line.substr(2));

				maxAABB.x = maxAABB.x < vertex.x ? vertex.x : maxAABB.x;
				maxAABB.y = maxAABB.y < vertex.y ? vertex.y : maxAABB.y;
				maxAABB.z = maxAABB.z < vertex.z ? vertex.z : maxAABB.z;

				minAABB.x = minAABB.x > vertex.x ? vertex.x : minAABB.x;
				minAABB.y = minAABB.y > vertex.y ? vertex.y : minAABB.y;
				minAABB.z = minAABB.z > vertex.z ? vertex.z : minAABB.z;

				vertices.push_back(vertex);
			}
			else if (line.substr(0, 2) == "-n")
			{
				normals.push_back(string_to_vec3(line.substr(2)));
			}
			else if (line.substr(0, 2) == "-t")
			{
				textureCoords.push_back(string_to_vec2(line.substr(2)));
			}
			else if (line.substr(0, 2) == "-g")
			{
				std::string imgName = line.substr(3);
				Texture texture;
				std::cout << imgName << std::endl;
				texture.id = texture_from_file(imgName.c_str(), directory, false);
				texture.type = "";
				texture.path = imgName;
				textures.push_back(texture);
				textures_loaded.push_back(texture);
				
				break;
			}
		}

		for (size_t k = 0; k < vertices.size(); k++)
		{
			Vertex vertex = Vertex {
				vertices[k],
				(k < normals.size() ? normals[k] : glm::vec3(0)),
				(k < textureCoords.size() ? textureCoords[k] : glm::vec2(0))
			};
			//set_vertex_bone_data(vertex, i, 1.0f);
			vertices1.push_back(vertex);
		}

		std::vector<unsigned int> identityIndices;
		for (unsigned int j = 0; j < vertices1.size(); ++j)
			identityIndices.push_back(j);

		meshes.push_back(new Mesh(vertices1, identityIndices, textures, i));
		std::cout << "COMPLETED LOADING A MESH" << std::endl;

		vertices1.clear() ;
		vertices.clear();
		normals.clear();
		textureCoords.clear();
		textures.clear();
	}

	//update to pass from blender to here.
	//will move to each material.
	mat.ambient = glm::vec3(1.0f);
	mat.specular = glm::vec3(1.0f);
	mat.diffuse = glm::vec3(1.0f);
	mat.shininess = 1.0f;

	glm::vec3 translation;
	glm::quat rotation;
	glm::vec3 scale;

	if (std::getline(file, line))// get # Animation
	{
		m_animator = new Animator(m_BoneInfo);

		for (int i = 0; i < frames; i++)
		{
			std::getline(file, line);
			for(int j = 0; j < numberOfMeshes; j++)
			{
				for (int k = 0; k < 3; k++)
				{
					std::getline(file, line);
					if (line.substr(0, 3) == "-tr")
					{
						translation = string_to_vec3(line.substr(3));
					}
					else if (line.substr(0, 2) == "-r")
					{
						rotation = string_to_quat(line.substr(2));
					}
					else if (line.substr(0, 2) == "-s")
					{
						scale = string_to_vec3(line.substr(2));
						animation->m_bones[j]->add_animation_frame(new Frame{ translation, rotation, scale });
					}
					else {
						std::cout << "ERROR READING FRAME: " << i << std::endl;
					}
				}
			}
		}

		m_animator->add_animation(animationName, animation);
		m_animator->set_animation(animationName);
	}
}

//ugly fix later
glm::vec3 Model::string_to_vec3(const std::string& csvString) {
	std::vector<float> floatArray;
	std::stringstream ss(csvString);
	std::string segment;

	while (std::getline(ss, segment, ',')) {
		float value = std::stof(segment);
		floatArray.push_back(value);
	}
	return glm::vec3(floatArray[0], floatArray[1], floatArray[2]);
}

glm::vec2 Model::string_to_vec2(const std::string& csvString) {
	std::vector<float> floatArray;
	std::stringstream ss(csvString);
	std::string segment;

	while (std::getline(ss, segment, ',')) {
		float value = std::stof(segment);
		floatArray.push_back(value);
	}
	return glm::vec2(floatArray[0], floatArray[1]);
}

glm::mat4 Model::string_to_mat4(const std::string& line) {
	glm::mat4 mat(1.0f);
	std::stringstream ss(line);
	std::vector<float> values;
	float val;
	char comma;

	while (ss >> val) {
		values.push_back(val);
		ss >> comma;
		if (ss.fail()) break;
	}

	if (values.size() != 16) {
		throw std::runtime_error("Expected 16 floats in -m line.");
	}

	for (int col = 0; col < 4; ++col)
		for (int row = 0; row < 4; ++row)
			mat[col][row] = values[row * 4 + col];

	return mat;
}

glm::quat Model::string_to_quat(const std::string& line) {
	std::stringstream ss(line);
	float values[4];
	float val;
	char comma;
	int i = 0;

	while (ss >> val) {
		values[i] = val;
		ss >> comma;
		i++;
		if (ss.fail()) break;
	}

	float x = values[0];
	float y = values[1];
	float z = values[2];
	float w = values[3];

	glm::quat test = glm::quat(x,y,z,w);

	return test;
}

std::vector<unsigned int> Model::string_to_unsigned_int_array(const std::string& csvString) {
	std::vector<unsigned int> intArray;
	std::stringstream ss(csvString);
	std::string segment;

	while (std::getline(ss, segment, ',')) {
		unsigned int value = std::stoi(segment);
		intArray.push_back(value);
	}
	return intArray;
}

void Model::processNode(aiNode* node, const aiScene* scene)
{
	for (unsigned int i = 0; i < node->mNumMeshes; i++)
	{
		aiMesh* mesh = scene->mMeshes[node->mMeshes[i]];
		meshes.push_back(processMesh(mesh, scene));

		maxAABB = glm::vec3(mesh->mAABB.mMax.x, mesh->mAABB.mMax.y, mesh->mAABB.mMax.z);
		minAABB = glm::vec3(mesh->mAABB.mMin.x, mesh->mAABB.mMin.y, mesh->mAABB.mMin.z);
	}
	for (unsigned int i = 0; i < node->mNumChildren; i++)
	{
		processNode(node->mChildren[i], scene);
	}
}

Mesh* Model::processMesh(aiMesh* mesh, const aiScene* scene)
{
	std::vector<Vertex> vertices;
	std::vector<unsigned int> indices;
	std::vector<Texture> textures;

	for (unsigned int i = 0; i < mesh->mNumVertices; i++)
	{
		Vertex vertex;
		vertex.Position.x = mesh->mVertices[i].x;
		vertex.Position.y = mesh->mVertices[i].y;
		vertex.Position.z = mesh->mVertices[i].z;

		if (mesh->HasNormals())
		{
			vertex.Normal.x = mesh->mNormals[i].x;
			vertex.Normal.y = mesh->mNormals[i].y;
			vertex.Normal.z = mesh->mNormals[i].z;

		}
		else
		{
			std::cout << "Missing normal" << std::endl;
		}

		if (mesh->mTextureCoords[0])
		{
			glm::vec2 vec;

			vec.x = mesh->mTextureCoords[0][i].x;
			vec.y = mesh->mTextureCoords[0][i].y;
			vertex.texCoords = vec;

			if (vec.x < 0.0f || vec.x > 1.0f || vec.y < 0.0f || vec.y > 1.0f)
			{
				std::cout << "UV[" << i << "] out of range: (" << vec.x << ", " << vec.y << ")" << std::endl;
			}
		}
		else {
			vertex.texCoords = glm::vec2(0.0f, 0.0f);
		}
		vertices.push_back(vertex);
	}

	for (unsigned int i = 0; i < mesh->mNumFaces; i++)
	{
		aiFace face = mesh->mFaces[i];

		for (unsigned int j = 0; j < face.mNumIndices; j++)
		{
			indices.push_back(face.mIndices[j]);
		}
	}

	aiMaterial* material = scene->mMaterials[mesh->mMaterialIndex];

	std::cout << "Material: " << material->GetName().C_Str() << std::endl;
	for (unsigned int i = 0; i < material->mNumProperties; ++i) {
		aiMaterialProperty* prop = material->mProperties[i];
		std::cout << "Key: " << prop->mKey.C_Str()
			<< ", Semantic: " << prop->mSemantic
			<< ", Index: " << prop->mIndex
			<< ", Type: " << prop->mType << std::endl;
	}


	if (AI_SUCCESS == aiGetMaterialFloat(material, AI_MATKEY_SHININESS, &mat.shininess)) {
	}
	else {
		mat.shininess = 20.0f;
		std::cout << "ERROR READING SHININESS " << material->GetName().C_Str() <<std::endl;
	}

	aiColor3D ambient;
	aiColor3D specular;
	aiColor3D diffuse;

	if (material->Get("$clr.ambient", 0, 0, ambient) == AI_SUCCESS) {
		mat.ambient = glm::vec3(ambient.r, ambient.g, ambient.b);
	}else {
		std::cout << "ERROR READING AMBIENT " << material->GetName().C_Str() << std::endl;

	}
	if (material->Get("$clr.specular", 0, 0, specular) == AI_SUCCESS) {
		mat.specular = glm::vec3(specular.r, specular.g, specular.b);
	}
	else {
		std::cout << "ERROR READING SPECULAR " << material->GetName().C_Str() << std::endl;

	}
	if (material->Get("$clr.diffuse", 0, 0, diffuse) == AI_SUCCESS) {
		mat.diffuse = glm::vec3(diffuse.r, diffuse.g, diffuse.b);
	}
	else {
		std::cout << "ERROR READING DIFFUSE " << material->GetName().C_Str() << std::endl;
	}

	std::vector<Texture> diffuseMaps = loadMaterialTextures(material, aiTextureType_DIFFUSE, "texture_diffuse");
	textures.insert(textures.end(), diffuseMaps.begin(), diffuseMaps.end());

	std::vector<Texture> specularMaps = loadMaterialTextures(material, aiTextureType_SPECULAR, "texture_specular");
	textures.insert(textures.end(), specularMaps.begin(), specularMaps.end());

	std::vector<Texture> normalMaps = loadMaterialTextures(material, aiTextureType_HEIGHT, "texture_normal");
	textures.insert(textures.end(), normalMaps.begin(), normalMaps.end());

	std::vector<Texture> heightMaps = loadMaterialTextures(material, aiTextureType_AMBIENT, "texture_height");
	textures.insert(textures.end(), heightMaps.begin(), heightMaps.end());

	return new Mesh(vertices, indices, textures);
}

std::vector<Texture> Model::loadMaterialTextures(aiMaterial* mat, aiTextureType type, std::string typeName)
{
	std::vector<Texture> textures;

	for (unsigned int i = 0; i < mat->GetTextureCount(type); i++)
	{
		aiString str;  
		mat->GetTexture(type, i, &str);

		bool skip = false;

		for (unsigned int j = 0; j < textures_loaded.size(); j++)
		{
			if (std::strcmp(textures_loaded[j].path.data(), str.C_Str()) == 0)
			{
				skip = true;
				break;
			}
		}
		if (!skip)
		{
			Texture texture;
			std::cout << str.C_Str() << std::endl;
			texture.id = texture_from_file(str.C_Str(), directory, false);
			texture.type = typeName;
			texture.path = str.C_Str();
			textures.push_back(texture);
			textures_loaded.push_back(texture);
		}
	}
	return textures;
}

// duplicated with ui text fix later.
unsigned int Model::texture_from_file(const char* path, const std::string& directory, bool gamma)
{
	std::string filename = std::string(path);
	filename = directory + '/' + filename;

	unsigned int textureID;
	glGenTextures(1, &textureID);

	int width, height, nrComponents;
	unsigned char* data = stbi_load(filename.c_str(), &width, &height, &nrComponents, 0);
	if (data)
	{
		GLenum format{};
		if (nrComponents == 1)
			format = GL_RED;
		else if (nrComponents == 3)
			format = GL_RGB;
		else if (nrComponents == 4)
			format = GL_RGBA;

		glBindTexture(GL_TEXTURE_2D, textureID);
		glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
		glGenerateMipmap(GL_TEXTURE_2D);

		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		stbi_image_free(data);
	}
	else
	{
		std::cout << filename << " Texture failed to load at path: " << path << std::endl;
		stbi_image_free(data);
	}

	return textureID;
}

glm::vec3 Model::getMinAABB() const
{
	return minAABB;
}

glm::vec3 Model::getMaxAABB() const
{
	return maxAABB;
}

void Model::set_vertex_bone_data(Vertex& vertex, int boneID, float weight)
{
	/*vertex.m_Weights[0] = weight;
	vertex.m_BoneIDs[0] = boneID;*/
}


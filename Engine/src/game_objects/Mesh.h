#ifndef MESH_H
#define MESH_H
#include<string>
#include<vector>
#include<iostream>
#include<glm/glm.hpp>
#include"renderer/Shader.h"

#define MAX_BONE_INFLUENCE 4

struct Vertex {
    glm::vec3 Position;
    glm::vec3 Normal;
    glm::vec2 texCoords;
};

struct Texture {
    unsigned int id;
    std::string type;
    std::string path;
};

class Mesh
{
    public:
        Mesh(std::vector<Vertex> vertices, std::vector<unsigned int> indices, std::vector<Texture> textures);
        Mesh(std::vector<Vertex> vertices, std::vector<unsigned int> indices, std::vector<Texture> textures, int boneId);
        void draw(Shader& shader);
        std::vector<Vertex> vertices;
        int boneId;
    private:
        std::vector<unsigned int> indices;
        std::vector<Texture> textures;
        unsigned int VAO;
        unsigned int VBO, EBO;
        void setupMesh();
};
#endif

#pragma once

#include <functional> 
#include <UniDx.h>
#include <UniDx/Renderer.h>

// サイズ１のキューブをN個繋げるメッシュ
class ChainRender : public UniDx::MeshRenderer
{
public:
    explicit ChainRender(int num) : chainNum(num) {};

    template<typename TVertex>
    static std::unique_ptr<ChainRender> create(int num, const UniDx::u8string& shaderPath)
    {
        auto ptr = std::unique_ptr<ChainRender>(new ChainRender(num));
        ptr->AddMaterial<TVertex>(shaderPath);
        ptr->createVertexBuffer = [](ChainRender&, UniDx::SubMesh& submesh) { submesh.createBuffer<TVertex>(); };
        return ptr;
    }
    template<typename TVertex>
    static std::unique_ptr<ChainRender> createWithSkin(int num, const UniDx::u8string& shaderPath)
    {
        auto ptr = std::unique_ptr<ChainRender>(new ChainRender(num));
        ptr->AddMaterial<TVertex>(shaderPath);
        ptr->useSkinVertexBuffer<TVertex>();
        return ptr;
    }
    template<typename TVertex>
    static std::unique_ptr<ChainRender> create(int num, const UniDx::u8string& shaderPath, const UniDx::u8string& texturePath)
    {
        auto ptr = std::unique_ptr<ChainRender>(new ChainRender(num));
        ptr->AddMaterial<TVertex>(shaderPath, texturePath);
        ptr->createVertexBuffer = [](ChainRender&, UniDx::SubMesh& submesh) { submesh.createBuffer<TVertex>(); };
        return ptr;
    }
    template<typename TVertex>
    static std::unique_ptr<ChainRender> createWithSkin(int num, const UniDx::u8string& shaderPath, const UniDx::u8string& texturePath)
    {
        auto ptr = std::unique_ptr<ChainRender>(new ChainRender(num));
        ptr->AddMaterial<TVertex>(shaderPath, texturePath);
        ptr->useSkinVertexBuffer<TVertex>();
        return ptr;
    }

protected:
    virtual void OnEnable() override;
    virtual void bindPerObject() override;

private:
    template<typename TVertex>
    void useSkinVertexBuffer()
    {
        enableSkin = true;
        createVertexBuffer = [](ChainRender& chain, UniDx::SubMesh& submesh) {
            submesh.createBuffer<TVertex>([&chain](std::span<TVertex> vertices) {
                for (size_t i = 0; i < vertices.size(); ++i)
                {
                    vertices[i].weight = chain.weights[i];
                }
            });
        };
    }

    UniDx::ComPtr<ID3D11Buffer> constantBufferLocal;
    std::function<void(ChainRender&, UniDx::SubMesh&)> createVertexBuffer;
    std::vector<UniDx::Vector3> positions;
    std::vector<UniDx::Vector2> uv;
    std::vector<UniDx::Vector3> normals;
    std::vector<uint32_t> indices;
    std::vector<float> weights;
    int chainNum;
    bool enableSkin = false;

    void createVertex();
    void createLocalBuffer();
};


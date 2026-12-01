#include "ChainRender.h"

#include <UniDx/D3DManager.h>

using namespace UniDx;

void ChainRender::OnEnable()
{
    MeshRenderer::OnEnable();

    // メッシュの初期化
    mesh.submesh.clear();
    auto submesh = std::make_shared<SubMesh>();
    submesh->topology = D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST;

    // 頂点情報の作成
    createVertex();

    submesh->positions = std::span<const Vector3>(positions.data(), positions.size());
    submesh->uv = std::span<const Vector2>(uv.data(), uv.size());
    submesh->normals = std::span<const Vector3>(normals.data(), normals.size());
    submesh->indices = std::span<const uint32_t>(indices.data(), indices.size());

    if (createVertexBuffer)
    {
        createVertexBuffer(*this, *submesh);
    }

    mesh.submesh.push_back(std::move(submesh));

    if (enableSkin)
    {
        createLocalBuffer();
    }
}


void ChainRender::bindPerObject()
{
    if (!enableSkin)
    {
        // ブレンドが有効でない場合はベースと同じ
        MeshRenderer::bindPerObject();
        return;
    }

    auto context = D3DManager::getInstance()->GetContext();

    // 子のローカル変換はシェーダーでブレンドするので、b9 には親の行列を渡す。
    const ConstantBufferPerObject object{
        transform->parent ? transform->parent->localToWorldMatrix() : Matrix4x4::identity
    };
    ID3D11Buffer* objectBuffer = constantBufferPerObject.Get();
    context->UpdateSubresource(objectBuffer, 0, nullptr, &object, 0, 0);
    context->VSSetConstantBuffers(CB_PerObject, 1, &objectBuffer);

    const Matrix4x4& local = transform->localMatrix();
    ID3D11Buffer* localBuffer = constantBufferLocal.Get();
    context->UpdateSubresource(localBuffer, 0, nullptr, &local, 0, 0);
    context->VSSetConstantBuffers(CB_User1, 1, &localBuffer);
}


void ChainRender::createVertex()
{
    // 頂点・UV・法線・インデックス初期化
    positions.clear();
    uv.clear();
    normals.clear();
    indices.clear();
    weights.clear();

    // キューブの6面のうち、X方向の隣接面は省略
    // 残す面: +Y, -Y, +Z, -Z, +X(端), -X(端)
    // 各面ごとに4頂点・2三角形

    for (int i = 0; i < chainNum; ++i) {
        float x = static_cast<float>(i) - chainNum * 0.5f;

        // 端の面のみ
        if (i == 0) {
            // -X面
            Vector3 normal(-1, 0, 0);
            std::array<Vector3, 4> verts = {
                Vector3(x, -0.5, -0.5),
                Vector3(x, 0.5, -0.5),
                Vector3(x, 0.5, 0.5),
                Vector3(x, -0.5, 0.5)
            };
            for (int v = 0; v < 4; ++v) {
                positions.push_back(verts[v]);
                uv.push_back(Vector2(0, float(v % 2))); // u=0固定, vループ
                normals.push_back(normal);
                weights.push_back(0);
            }
            uint32_t base = static_cast<uint32_t>(positions.size()) - 4;
            indices.insert(indices.end(), { base, base + 2, base + 1, base, base + 3, base + 2 });
        }
        if (i == chainNum - 1) {
            // +X面
            Vector3 normal(1, 0, 0);
            std::array<Vector3, 4> verts = {
                Vector3(x + 1, -0.5, -0.5),
                Vector3(x + 1, -0.5, 0.5),
                Vector3(x + 1, 0.5, 0.5),
                Vector3(x + 1, 0.5, -0.5)
            };
            for (int v = 0; v < 4; ++v) {
                positions.push_back(verts[v]);
                uv.push_back(Vector2(1, float(v % 2))); // u=1固定, vループ
                normals.push_back(normal);
                weights.push_back(1);
            }
            uint32_t base = static_cast<uint32_t>(positions.size()) - 4;
            indices.insert(indices.end(), { base, base + 2, base + 1, base, base + 3, base + 2 });
        }

        // +Y面
        {
            Vector3 normal(0, 1, 0);
            std::array<Vector3, 4> verts = {
                Vector3(x, 0.5, -0.5),
                Vector3(x + 1, 0.5, -0.5),
                Vector3(x + 1, 0.5, 0.5),
                Vector3(x, 0.5, 0.5)
            };
            for (int v = 0; v < 4; ++v) {
                float u = (float)i / chainNum;
                float u2 = (float)(i + 1) / chainNum;
                float vval = (v < 2) ? 0.0f : 1.0f;
                positions.push_back(verts[v]);
                uv.push_back(Vector2(v == 0 || v == 3 ? u : u2, vval));
                normals.push_back(normal);
                weights.push_back(v == 0 || v == 3 ? u : u2);
            }
            uint32_t base = static_cast<uint32_t>(positions.size()) - 4;
            indices.insert(indices.end(), { base, base + 2, base + 1, base, base + 3, base + 2 });
        }
        // -Y面
        {
            Vector3 normal(0, -1, 0);
            std::array<Vector3, 4> verts = {
                Vector3(x, -0.5, -0.5),
                Vector3(x, -0.5, 0.5),
                Vector3(x + 1, -0.5, 0.5),
                Vector3(x + 1, -0.5, -0.5)
            };
            for (int v = 0; v < 4; ++v) {
                float u = (float)i / chainNum;
                float u2 = (float)(i + 1) / chainNum;
                float vval = (v < 2) ? 0.0f : 1.0f;
                positions.push_back(verts[v]);
                uv.push_back(Vector2(v < 2 ? u : u2, vval));
                normals.push_back(normal);
                weights.push_back(v < 2 ? u : u2);
            }
            uint32_t base = static_cast<uint32_t>(positions.size()) - 4;
            indices.insert(indices.end(), { base, base + 2, base + 1, base, base + 3, base + 2 });
        }
        // +Z面
        {
            Vector3 normal(0, 0, 1);
            std::array<Vector3, 4> verts = {
                Vector3(x, -0.5, 0.5),
                Vector3(x, 0.5, 0.5),
                Vector3(x + 1, 0.5, 0.5),
                Vector3(x + 1, -0.5, 0.5)
            };
            for (int v = 0; v < 4; ++v) {
                float u = (float)i / chainNum;
                float u2 = (float)(i + 1) / chainNum;
                float vval = (v < 2) ? 0.0f : 1.0f;
                positions.push_back(verts[v]);
                uv.push_back(Vector2(v < 2 ? u : u2, vval));
                normals.push_back(normal);
                weights.push_back(v < 2 ? u : u2);
            }
            uint32_t base = static_cast<uint32_t>(positions.size()) - 4;
            indices.insert(indices.end(), { base, base + 2, base + 1, base, base + 3, base + 2 });
        }
        // -Z面
        {
            Vector3 normal(0, 0, -1);
            std::array<Vector3, 4> verts = {
                Vector3(x, -0.5, -0.5),
                Vector3(x + 1, -0.5, -0.5),
                Vector3(x + 1, 0.5, -0.5),
                Vector3(x, 0.5, -0.5)
            };
            for (int v = 0; v < 4; ++v) {
                float u = (float)i / chainNum;
                float u2 = (float)(i + 1) / chainNum;
                float vval = (v < 2) ? 0.0f : 1.0f;
                positions.push_back(verts[v]);
                uv.push_back(Vector2(v == 0 || v == 3 ? u : u2, vval));
                normals.push_back(normal);
                weights.push_back(v == 0 || v == 3 ? u : u2);
            }
            uint32_t base = static_cast<uint32_t>(positions.size()) - 4;
            indices.insert(indices.end(), { base, base + 2, base + 1, base, base + 3, base + 2 });
        }
    }
}


void ChainRender::createLocalBuffer()
{
    // 行列用の定数バッファ生成
    D3D11_BUFFER_DESC desc{};
    desc.ByteWidth = sizeof(Matrix4x4);
    desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    desc.CPUAccessFlags = 0;
    desc.Usage = D3D11_USAGE_DEFAULT;
    D3DManager::getInstance()->GetDevice()->CreateBuffer(&desc, nullptr, constantBufferLocal.ReleaseAndGetAddressOf());
}

# Kiểm kê texture/material Jaeger (read-only)

Phạm vi: đọc metadata của đủ 8 Jaeger, importer/preparer, glTF/GLB nguồn và header ảnh bằng Pillow; không chạy UE, không sửa asset/code. JSON chi tiết: `/home/hiepcao/pacific rim/PACI1/Saved/Verification/ModelClarity/source-textures.json`.

## Kết quả chính

Không có ảnh được tham chiếu trong metadata bị mất trên đĩa. Kích thước ảnh generated khớp nguồn đã đối chiếu; không thấy bước resize trong preparer/importer. 5/8 Jaeger có normal map. CoyoteTango, HorizonBrave, TacitRonin không có normal map ngay trong GLB nguồn, nên không thể khôi phục chi tiết normal bằng cách nối lại texture sẵn có. Mất PBR và UV vẫn là lỗi chuyển material có bằng chứng, nhưng chưa chứng minh là nguyên nhân duy nhất của mờ đồng loạt.

| Model | Material / có normal | Ảnh generated | Độ phân giải thực | Nhận định |
|---|---:|---:|---|---|
| ChernoAlpha | 4 / 4 | 18 | Mọi ảnh 2048×2048 | Đủ base/normal/roughness/metallic, emissive ở body/top; texture set được nối lại theo tên phần. |
| CoyoteTango | 4 / 0 | 1 | Base 1024×512; nguồn có thêm 2 ảnh cùng kích thước | Mất packed metallicRoughness và specularTexture của Coyotetango. Đây cũng là model có trần độ phân giải thấp nhất. |
| CrimsonTyphoon | 9 / 7 | 25 | Mọi ảnh 1024×1024 | 7 normal, packed roughness G / metallic B được bảo toàn. Bras Driot Arriere Arm 2 chỉ base; Head 2 chỉ packed PBR; không có normal tương ứng trong thư mục texture cung cấp. |
| GipsyDanger | 20 / 13 | 39 | Thân/chi chính 2048²; addon/weap 1024²; Diffuse 512²; glass base 128² nhưng normal 2048²; đèn 128²; effect 1024² hoặc 1024×256; searchlight 64×1024 | Normal thân/chi vẫn có, nhưng mất scalar roughness, glass PBR, specular texture và UV1 normal của hai material. |
| HorizonBrave | 1 / 0 | 2 | Base + emissive 1024² | Nguồn không normal/PBR texture; source unlit bị đổi sang material lit. |
| RomeoBlue | 1 / 1 | 2 | Base + normal 1024² | Hai texture cung cấp đều được nối; chưa khảo sát semantic scalar FBX. |
| StrikerEureka | 11 / 11 | 3 dùng chung | Base/normal 2048², glow 1024² | Đủ 3 texture được cung cấp; không có roughness/metallic texture trong thư mục nguồn. Chưa khảo sát scalar trong blend/FBX. |
| TacitRonin | 1 / 0 | 1 | Base/emissive dùng chung 1024² | Nguồn cũng dùng cùng ảnh cho base và emissive, nên đây không phải lỗi gán nhầm của importer. Roughness nguồn 0.985857864 bị bỏ. |

## Lỗi chuyển material và sửa cụ thể

1. **Mất scalar PBR toàn pipeline.** `Scripts/prepare_jaegers.py:59` chỉ lưu color + textures; không lưu metallic/roughness khi socket không nối texture. `Scripts/import_jaegers.py:28` chỉ nối texture, không dựng constant metallic/roughness. Nguồn Gipsy các chi có roughness `0.0390625`, body/head/upperleg `0.4`; nguồn Coyote RedLight `0.780710264926573`, Light `0.8202305271710714`, Visor `0.8211145618000169`; Tacit `0.9858578643762691`. Các giá trị này không xuất hiện trong metadata. Sửa: thêm trường scalar vào metadata từ đúng source/BSDF, nối constant khi không có texture (và multiply factor khi có). Không tự đặt mọi robot metallic=1: Gipsy nguồn ghi metallicFactor=0.
2. **Mất packed PBR CoyoteTango.** GLB material `Coyotetango` tham chiếu `pbrMetallicRoughness.metallicRoughnessTexture.index=1` và `KHR_materials_specular.specularTexture.index=2`; cả 3 ảnh embedded là 1024×512. Metadata chỉ có `Image_0.png`. Preparer chỉ theo trực tiếp TEX_IMAGE hoặc NORMAL_MAP (`Scripts/prepare_jaegers.py:64`), bỏ node tách channel. Sửa: đọc trực tiếp binding glTF hoặc duyệt Separate Color/Math cần thiết; bảo toàn roughness G / metallic B, linear sampling. Specular extension phải xử lý theo semantic kênh của glTF, không nối RGB mù quáng.
3. **Mất packed PBR Gipsy glass.** glTF material `glass` tham chiếu texture index13, URI `textures/glass_metallicRoughness.png`, ảnh 128×128 tồn tại. Metadata bỏ cả roughness/metallic. Sửa: khôi phục ảnh này và channels G/B.
4. **Mất UV normal của Gipsy.** glTF `addon_parts.normalTexture.texCoord=1` (texture3), `Diffuse.normalTexture.texCoord=1` (texture42). Metadata không ghi UV; importer TextureSample không đặt coordinates/const_coordinate, mặc định UV0. Sửa: giữ texture coordinate index trong metadata và đặt TextureSample const_coordinate=1 hoặc TextureCoordinate phù hợp; kiểm tra mesh FBX thực sự giữ UV1 trước khi lưu material.
5. **Mất specular ảnh Gipsy.** Body index11, Weap index24, Shoulderpad_left index40 có `KHR_materials_specular.specularTexture`; metadata không có. Đây là khác biệt material có thể đổi phản chiếu/chi tiết, không khẳng định gây blur. Sửa nếu thuộc phạm vi phục hồi fidelity: giữ extension và chuyển đúng hệ specular UE.
6. **Mất shading/opacity/emission semantics.** Horizon source có `KHR_materials_unlit` và alphaMode MASK; importer không set unlit/mask. Nhiều Gipsy glass/effect có alphaMode BLEND; importer không nối opacity hoặc đặt blend mode. Crimson Head1/Torse có emissiveStrength=10 nhưng importer chỉ nối texture trực tiếp. Những khác biệt này cần xem theo material cụ thể, không áp dụng toàn robot. Tách khỏi việc khắc phục mờ nếu cần giữ phạm vi nhỏ.

## Phần đã đúng và giới hạn kiểm chứng

Importer `Scripts/import_jaegers.py:55` phân normal bằng semantic, tắt sRGB cho normal/PBR và dùng TC_NORMALMAP; texture sample normal đúng sampler. Crimson channel G/B được ghi và importer dùng trường channels. Không có max_texture_size/LOD bias hay resize đặt trong hai script đã đọc. Điều này chỉ xác nhận source pipeline; cần parent kiểm tra persisted UE texture/material thực tế, residency/mips, scalability và render.

Chưa kiểm tra normal green-channel convention (OpenGL/DirectX), tangent basis, UV channels trong FBX/UE và material graph sau import; không kết luận normal đảo chiều. Không mở blend/FBX bằng Blender hay UE theo phân công. Không audit Kaiju vì không cần để kết luận 8 Jaeger và tránh mở rộng phạm vi. Không thêm ảnh hoặc tăng resolution giả để bù texture nguồn thấp.

File đã ghi: báo cáo này và JSON inventory; không thay đổi file khác. Kiểm tra: Python3 + Pillow đọc đủ mọi ảnh metadata, header embedded GLB và glTF external; tất cả generated references tồn tại, JSON parse hợp lệ. Không test runtime UE.

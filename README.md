# mdcc_mestrado_computacao_grafica

Mestrado em computação gráfica: trabalhos das disciplinas e projeto de dissertação.

| Pasta | Conteúdo |
|---|---|
| [project/](project/) | **Dissertação**: estimativa robusta de curvatura discreta (ver [project/README.md](project/README.md)) |
| [disciplines/](disciplines/) | Trabalhos das disciplinas (álgebra linear, modelagem geométrica) |
| [common/](common/) | Bibliotecas compartilhadas: `geometry` (vetores, malhas), `renderer` (GLFW + Vulkan + ImGui), `result` |

Compilação: `python build.py build` (dependências via vcpkg, ver [BUILD_SCRIPT_README.md](BUILD_SCRIPT_README.md)).

## Vulkan na GPU dentro do WSL

O Mesa do Ubuntu não traz o `dzn` (Vulkan sobre Direct3D 12), então no WSL o Vulkan cai no
`llvmpipe`, que desenha na **CPU** (malhas grandes ficam lentas). O programa imprime a GPU usada ao abrir
(`Vulkan: usando ...`). Para usar a placa de vídeo, compile o `dzn` no usuário (sem `sudo`):

```bash
B=~/.local/opt/mesa-dzn && mkdir -p $B/{debs,deps,src} && cd $B/debs
apt-get download bison flex libfl2 libx11-xcb-dev libxcb-dri3-dev libxcb-present-dev libxcb-shm0-dev \
  libxshmfence-dev libxshmfence1 libxcb-randr0-dev libxcb-sync-dev libxcb-xfixes0-dev libwayland-dev \
  wayland-protocols libxcb-render0-dev
for d in *.deb; do dpkg -x $d $B/deps; done
D=$B/deps/usr
sed -i "s|^prefix=/usr$|prefix=$D|" $D/lib/x86_64-linux-gnu/pkgconfig/*.pc $D/share/pkgconfig/*.pc
cd $D/lib/x86_64-linux-gnu && for l in *.so; do t=$(readlink $l); [ -e "$t" ] || ln -sf /usr/lib/x86_64-linux-gnu/$t $l; done
for h in /usr/include/xcb/*.h; do [ -e $D/include/xcb/$(basename $h) ] || ln -s $h $D/include/xcb/; done
python3 -m venv $B/venv && $B/venv/bin/pip install "meson>=1.6" mako pyyaml packaging
cd $B/src && curl -LO https://archive.mesa3d.org/mesa-25.2.8.tar.xz && tar xf mesa-25.2.8.tar.xz && cd mesa-25.2.8
export PATH=$B/venv/bin:$D/bin:$PATH PKG_CONFIG_PATH=$D/lib/x86_64-linux-gnu/pkgconfig:$D/share/pkgconfig
meson setup build --prefix=$B/install --libdir=lib -Dbuildtype=release -Dvulkan-drivers=microsoft-experimental \
  -Dgallium-drivers= -Dplatforms=x11,wayland -Dopengl=false -Dglx=disabled -Degl=disabled -Dgbm=disabled \
  -Dgles1=disabled -Dgles2=disabled -Dllvm=disabled -Dlibunwind=disabled -Dvalgrind=disabled -Dzstd=disabled \
  -Dmicrosoft-clc=disabled
ninja -C build install
# Registra o driver para o usuário (o carregador do Vulkan procura aqui sozinho)
mkdir -p ~/.local/share/vulkan/icd.d
ln -sf $B/install/share/vulkan/icd.d/dzn_icd.x86_64.json ~/.local/share/vulkan/icd.d/
```

O renderer prefere a placa dedicada, depois a integrada, e só usa o `llvmpipe` se não houver outra.
O `dzn` avisa que "não é conforme" (é experimental); para voltar ao `llvmpipe`, apague o link em
`~/.local/share/vulkan/icd.d/`.

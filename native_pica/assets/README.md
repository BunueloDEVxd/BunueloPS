## Regenerate
Python 3.12+, numpy, scipy, Pillow, gltflib:
1. python prepare_user_banner.py
2. python pycgfx/main.py BPS_banner_exact.glb BPS_banner.cgfx
3. python replace_banner_model.py (requires BPS_banner.bin above with CWAV)
4. python build_banner.py --verify-only

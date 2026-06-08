# UESuperSplat

UESuperSplat is an Unreal Engine plugin for real-time 3D Gaussian Splatting rendering with 3DGS assets, 4DGS sequence actors, editor import support, and generated collision helpers.

## v1.0

- 3DGS `.ply` import and placement.
- Separate 3DGS and 4DGS actors.
- GPU splat rendering based on the integrated UESuperSplat renderer.
- Bounds, convex hull, and voxel grid collision generation.
- Saved collision cache for generated collision.
- Compatibility redirects for assets created before the UESuperSplat module rename.

## Install

Copy the `UESuperSplat` folder into your Unreal project `Plugins` directory, then rebuild or let Unreal compile the plugin on startup.

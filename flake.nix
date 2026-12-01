{
  description = "paintbrush — pixel-art esoteric language that compiles to C";

  # Use NixOS 25.11 (stable) for a reproducible dev environment.
  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-25.11";

  outputs = { self, nixpkgs }:
    let
      # Support both x86 and ARM on Linux and macOS.
      systems = [ "x86_64-linux" "aarch64-linux" "x86_64-darwin" "aarch64-darwin" ];
      forAllSystems = nixpkgs.lib.genAttrs systems;
    in {
      devShells = forAllSystems (system:
        let pkgs = nixpkgs.legacyPackages.${system}; in
        {
          default = pkgs.mkShell {
            packages = with pkgs; [ cmake gcc zlib python3 pkg-config SDL2 ];

            shellHook = ''
              echo "paintbrush dev shell ready"
            '';
          };
        }
      );

      formatter = forAllSystems (system: nixpkgs.legacyPackages.${system}.nixfmt-rfc-style);
    };
}

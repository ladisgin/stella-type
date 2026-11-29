{
  description = "Stella typechecker";
  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixpkgs-unstable";

  outputs = { self, nixpkgs, ... }:
    let
      forSystems = nixpkgs.lib.genAttrs [
        "aarch64-darwin" "x86_64-darwin" "aarch64-linux" "x86_64-linux"
      ];
    in {
      packages = forSystems (system:
        let pkgs = nixpkgs.legacyPackages.${system};
        in {
          default = pkgs.stdenv.mkDerivation {
            pname = "stella-type";
            version = "0.1.0";
            src = ./.;
            nativeBuildInputs = with pkgs; [ haskellPackages.BNFC flex bison ];
            doCheck = true;
            installPhase = ''
              install -Dm755 build/stella-type "$out/bin/stella-type"
            '';
          };
        });
      devShells = forSystems (system: {
        default = nixpkgs.legacyPackages.${system}.mkShell {
          inputsFrom = [ self.packages.${system}.default ];
        };
      });
    };
}

"""Verify Conan instrumentation identity across consumer configurations."""

import json
import os
import subprocess
import sys
from pathlib import Path


def test_instrumentation_configuration_is_part_of_package_identity(tmp_path: Path) -> None:
    """Keep automatic variants distinct without changing explicit overrides."""
    profile = tmp_path / 'profile'
    profile.write_text(
        '[settings]\nos=Linux\narch=x86_64\ncompiler=gcc\ncompiler.version=13\n'
        'compiler.libcxx=libstdc++11\ncompiler.cppstd=23\nbuild_type=Release\n',
        encoding='utf-8',
    )
    env = {**os.environ, 'CONAN_HOME': str(tmp_path / 'conan-home')}
    root = Path(__file__).resolve().parents[1]

    def package_id(configuration: str, policy: str) -> str:
        result = subprocess.run(
            [
                sys.executable,
                '-c',
                'import sys; from conan.cli.cli import main; sys.exit(main(sys.argv[1:]))',
                'graph',
                'info',
                str(root),
                '--lockfile',
                '',
                '--no-remote',
                '-pr:a',
                str(profile),
                '-c',
                'tools.graph:skip_test=True',
                '-c',
                f'user.synodic:configuration={configuration}',
                '-o',
                f'periapsis/*:instrumentation={policy}',
                '--format=json',
            ],
            env=env,
            capture_output=True,
            text=True,
            check=True,
        )
        return json.loads(result.stdout)['graph']['nodes']['0']['package_id']

    assert package_id('Development', 'auto') != package_id('Release', 'auto')
    assert package_id('Development', 'True') == package_id('Release', 'True')
    assert package_id('Development', 'False') == package_id('Release', 'False')

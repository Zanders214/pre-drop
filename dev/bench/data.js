window.BENCHMARK_DATA = {
  "lastUpdate": 1796321905048,
  "repoUrl": "https://github.com/ZandersAudio/pre-drop",
  "entries": {
    "ZandersPreDrop DSP": [
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "93be0f8fd1b0e06af7cefd20c43474476a2d2162",
          "message": "Merge pull request #4 from Zanders214/claude/juce-plugin-ci-setup-tqe6rx",
          "timestamp": "2026-06-25T17:20:25+03:00",
          "tree_id": "84b82e8254670e333f194296253e9af315eea37f",
          "url": "https://github.com/Zanders214/pre-drop/commit/93be0f8fd1b0e06af7cefd20c43474476a2d2162"
        },
        "date": 1782397419454,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 58086.235,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.545,
            "unit": "%"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "a83b4307c8d7f8332985cdaca2af12db84f355be",
          "message": "Merge pull request #5 from Zanders214/claude/optimize-dsp-hotpath\n\nOptimize DSP hot path: cache filter cutoffs (drop per-sample std::tan)",
          "timestamp": "2026-06-25T18:58:20+03:00",
          "tree_id": "6f04916ea0662605c2b05a70391d862bd98cb47a",
          "url": "https://github.com/Zanders214/pre-drop/commit/a83b4307c8d7f8332985cdaca2af12db84f355be"
        },
        "date": 1782403237182,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 45663.982,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.428,
            "unit": "%"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "8e7f4ddc9f81ede72a8b732b1ea88a3d1927a8c8",
          "message": "Merge pull request #6 from Zanders214/codex/automated-releases\n\nAdd automated cross-platform releases",
          "timestamp": "2026-07-14T18:42:31+02:00",
          "tree_id": "6d726284f0eaa36fc47941ce72596233ea8e5cc6",
          "url": "https://github.com/Zanders214/pre-drop/commit/8e7f4ddc9f81ede72a8b732b1ea88a3d1927a8c8"
        },
        "date": 1784047546996,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 41284.881,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.387,
            "unit": "%"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "a664ce50db16aad59d53257009a1a6a4a180f54c",
          "message": "Merge pull request #7 from Zanders214/dev\n\ndev to main",
          "timestamp": "2026-07-14T19:16:43+02:00",
          "tree_id": "6d726284f0eaa36fc47941ce72596233ea8e5cc6",
          "url": "https://github.com/Zanders214/pre-drop/commit/a664ce50db16aad59d53257009a1a6a4a180f54c"
        },
        "date": 1784049552395,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 41923.55,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.393,
            "unit": "%"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "d7a4ae1f3fbd237a5910f312c18708e63ceb9773",
          "message": "Merge pull request #9 from Zanders214/claude/ci-ccache\n\nCI: cache compiles with ccache and drop the duplicate Linux build",
          "timestamp": "2026-10-23T13:33:48+02:00",
          "tree_id": "c5f38133e81f0e9dcfb88961b8a47884750a2ab1",
          "url": "https://github.com/Zanders214/pre-drop/commit/d7a4ae1f3fbd237a5910f312c18708e63ceb9773"
        },
        "date": 1792755685625,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 37030.844,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.347,
            "unit": "%"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "9e59a3348333da633ac5ba67478f7e9601360e79",
          "message": "Merge pull request #8 from Zanders214/claude/riser-audible-earlier\n\nMake the riser noise audible soon after it engages",
          "timestamp": "2026-10-23T13:41:53+02:00",
          "tree_id": "8014b5324d85d9095c046e0e6af9d0c63a48eee0",
          "url": "https://github.com/Zanders214/pre-drop/commit/9e59a3348333da633ac5ba67478f7e9601360e79"
        },
        "date": 1792755778341,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 29811.791,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.279,
            "unit": "%"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "528cebb848501ae1f58346fa5d4efbae791cc45a",
          "message": "Merge pull request #10 from Zanders214/claude/sonar-quality-gate\n\nFix the SonarCloud quality gate and clear all 51 code smells",
          "timestamp": "2026-10-23T14:01:24+02:00",
          "tree_id": "8b9acf49f608e088f1ab18253cb2ec51d3cd3566",
          "url": "https://github.com/Zanders214/pre-drop/commit/528cebb848501ae1f58346fa5d4efbae791cc45a"
        },
        "date": 1792756963178,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 41936.486,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.393,
            "unit": "%"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "66af22fd6676b3b1e8ebc4ceb3f729c457f0cbc2",
          "message": "Merge pull request #11 from Zanders214/claude/sonar-branch-coverage\n\nSonar coverage: count real branch conditions, test the untested ones",
          "timestamp": "2026-10-23T14:20:31+02:00",
          "tree_id": "5874601cd7dd3985a2594ea06e58baa6854548ac",
          "url": "https://github.com/Zanders214/pre-drop/commit/66af22fd6676b3b1e8ebc4ceb3f729c457f0cbc2"
        },
        "date": 1792758408454,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 28708.1,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.269,
            "unit": "%"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "9524a888ef99f37fb1cfdf36219eeca2b50bd676",
          "message": "Merge pull request #12 from Zanders214/claude/effects-in-sync\n\nEffects: rise together from 0% and sit at the same level",
          "timestamp": "2026-10-23T17:11:54+02:00",
          "tree_id": "64ebef7f17135e943f739fbb860a6a5bfb58b22f",
          "url": "https://github.com/Zanders214/pre-drop/commit/9524a888ef99f37fb1cfdf36219eeca2b50bd676"
        },
        "date": 1792768617254,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 41877.532,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.393,
            "unit": "%"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "a106dc8883a693e007b2e839359cf24d1f3483ba",
          "message": "Merge pull request #13 from Zanders214/claude/riser-sample\n\nRiser: drop in your own sample, looped at the calibrated level",
          "timestamp": "2026-10-26T19:15:10+01:00",
          "tree_id": "41fd67449d631d5c6e258e8d8d410a92a8111a7f",
          "url": "https://github.com/Zanders214/pre-drop/commit/a106dc8883a693e007b2e839359cf24d1f3483ba"
        },
        "date": 1793038592245,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 36787.222,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.345,
            "unit": "%"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "f0d03797f4d6a07f94b69931b874d4ff0094642f",
          "message": "Merge pull request #14 from Zanders214/claude/track-linking\n\nLink tracks and returns to a main PreDrop, with per-track effect levels",
          "timestamp": "2026-10-26T20:18:32+01:00",
          "tree_id": "bf2e0dbc3caf89b2c7fedb236f7b774db67889f2",
          "url": "https://github.com/Zanders214/pre-drop/commit/f0d03797f4d6a07f94b69931b874d4ff0094642f"
        },
        "date": 1793042799403,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 36762.24,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.345,
            "unit": "%"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "98092afb75b45217f085e47e417265f626dbaae1",
          "message": "Merge pull request #15 from Zanders214/claude/simpler-linking\n\nSimpler linking: automatic hand-off, auto-TRACK, role menu",
          "timestamp": "2026-10-26T20:53:56+01:00",
          "tree_id": "7c88badc8372f60a460729f893076cba3258369d",
          "url": "https://github.com/Zanders214/pre-drop/commit/98092afb75b45217f085e47e417265f626dbaae1"
        },
        "date": 1793044508397,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 42592.991,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.399,
            "unit": "%"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "9f51b2e328227055689a06d1e43f49425fe5a37c",
          "message": "Merge pull request #16 from Zanders214/claude/plugin-slots\n\nUse your own VST3 as PreDrop's reverb or delay",
          "timestamp": "2026-10-27T01:45:44+01:00",
          "tree_id": "f5aea53bfa5239d6cc84f24c2aac2eca46542934",
          "url": "https://github.com/Zanders214/pre-drop/commit/9f51b2e328227055689a06d1e43f49425fe5a37c"
        },
        "date": 1793062040565,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 42708.196,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.4,
            "unit": "%"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "f24fe16979f0e47abda90c6034e0bf4acc6aa858",
          "message": "Merge pull request #17 from Zanders214/claude/sonar-cleanup\n\nClear the 32 SonarCloud issues",
          "timestamp": "2026-10-27T10:28:52+01:00",
          "tree_id": "4b1ecb6191f80ced35bd1fbb7f426084fb4b305a",
          "url": "https://github.com/Zanders214/pre-drop/commit/f24fe16979f0e47abda90c6034e0bf4acc6aa858"
        },
        "date": 1793093402560,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 30548.818,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.286,
            "unit": "%"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "6645918fbfded8f31ab52c9d9bf66dcf312774f7",
          "message": "Merge pull request #18 from Zanders214/claude/riser-timing\n\nRiser timing: tempo, meter, bar-locked playback and a RISER view",
          "timestamp": "2026-10-27T11:27:16+01:00",
          "tree_id": "d652fa517062bd3b0da625ed41bd7541a8d7bd73",
          "url": "https://github.com/Zanders214/pre-drop/commit/6645918fbfded8f31ab52c9d9bf66dcf312774f7"
        },
        "date": 1793096921976,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 42652.046,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.4,
            "unit": "%"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "13c394b0fa7b7c47c2a8e5167fd8dba10f7a5625",
          "message": "Merge pull request #19 from Zanders214/claude/effect-settings\n\nEdit the built-in effects in their own views, and save presets",
          "timestamp": "2026-10-27T13:15:14+01:00",
          "tree_id": "9dbaa44f4fe0ede68aef6fdd9a8b677fba01a4c3",
          "url": "https://github.com/Zanders214/pre-drop/commit/13c394b0fa7b7c47c2a8e5167fd8dba10f7a5625"
        },
        "date": 1793103388571,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 37178.043,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.349,
            "unit": "%"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "4db36380b8b09d6332dba2a47e0d69cf7c26c8c6",
          "message": "Merge pull request #20 from Zanders214/claude/sonar-new-code\n\nClear SonarCloud's 57 open issues",
          "timestamp": "2026-10-27T13:48:19+01:00",
          "tree_id": "38612fe0f3660260de757ffc801c273edf13b77a",
          "url": "https://github.com/Zanders214/pre-drop/commit/4db36380b8b09d6332dba2a47e0d69cf7c26c8c6"
        },
        "date": 1793105392062,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 52041.709,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.488,
            "unit": "%"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "542668ea3353c6f2005bfc69a9609ba89538aacf",
          "message": "Merge pull request #21 from Zanders214/claude/downlifter\n\nAdd a downlifter: after the drop, the riser falls and the tails ring out",
          "timestamp": "2026-10-28T01:11:12+01:00",
          "tree_id": "f29ac3cd0213768f60288a65b49e25997c048f0b",
          "url": "https://github.com/Zanders214/pre-drop/commit/542668ea3353c6f2005bfc69a9609ba89538aacf"
        },
        "date": 1793146358392,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 53993.986,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.506,
            "unit": "%"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "80945f0107bf086abe290ddcb92b7a59757505ac",
          "message": "Merge pull request #22 from Zanders214/claude/downlifter-tails\n\nLet the downlifter keep as much of the reverb and delay as you choose",
          "timestamp": "2026-10-28T10:52:51+01:00",
          "tree_id": "7d6314d37bb079a2381c630fe2f157d12d99522c",
          "url": "https://github.com/Zanders214/pre-drop/commit/80945f0107bf086abe290ddcb92b7a59757505ac"
        },
        "date": 1793181257314,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 37506.292,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.352,
            "unit": "%"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "81440d113fe8b23a06a146a7e900d87d8c3c36f2",
          "message": "Merge pull request #23 from Zanders214/claude/modest-volta-vmbfty\n\nAdd an AAX build for Pro Tools on macOS and Windows",
          "timestamp": "2026-11-07T17:21:31+01:00",
          "tree_id": "24aa40be7ba12da01cc3e4c991909d22e18c48da",
          "url": "https://github.com/Zanders214/pre-drop/commit/81440d113fe8b23a06a146a7e900d87d8c3c36f2"
        },
        "date": 1794068711073,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 55400.778,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.519,
            "unit": "%"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "69268b9996f79dbb9fd5577dbc4ab8d978e30405",
          "message": "Merge pull request #24 from Zanders214/claude/zanders-rack-look\n\nGive PreDrop the Zanders rack look, in light, dark and Auto",
          "timestamp": "2026-11-29T20:06:54+01:00",
          "tree_id": "b9ce23aa15145ce1e2d17285603bc25e2c1fde56",
          "url": "https://github.com/Zanders214/pre-drop/commit/69268b9996f79dbb9fd5577dbc4ab8d978e30405"
        },
        "date": 1795979454691,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 54385.887,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.51,
            "unit": "%"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "f184a171e85106646c3df9851b58c46b031a6d46",
          "message": "Merge pull request #25 from Zanders214/claude/zanders-rack-look\n\nClear SonarCloud's 27 open issues",
          "timestamp": "2026-11-29T21:04:59+01:00",
          "tree_id": "557c9944d88a2ed736289cfdcdc35dc5ec3218e2",
          "url": "https://github.com/Zanders214/pre-drop/commit/f184a171e85106646c3df9851b58c46b031a6d46"
        },
        "date": 1795982752264,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 45537.109,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.427,
            "unit": "%"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "afd27749712dec8272cdf407cdae0ec327cdb9e9",
          "message": "Merge pull request #26 from Zanders214/claude/downlifter-after-silence\n\nPick up from silence when the host skipped PreDrop through a quiet stretch",
          "timestamp": "2026-11-30T02:28:12+01:00",
          "tree_id": "f9085f6386b68fe9c66eec6c2c08b0e88d935068",
          "url": "https://github.com/Zanders214/pre-drop/commit/afd27749712dec8272cdf407cdae0ec327cdb9e9"
        },
        "date": 1796002147724,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 54400.766,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.51,
            "unit": "%"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "0bbb62b361936062f78498a4f38eed0f08cbfef2",
          "message": "Merge pull request #27 from Zanders214/claude/faster-process-block\n\nMake PreDrop's audio processing about 19% faster",
          "timestamp": "2026-11-30T11:00:37+01:00",
          "tree_id": "b928d08e7009a1406eef7e2478dab3e71663ac58",
          "url": "https://github.com/Zanders214/pre-drop/commit/0bbb62b361936062f78498a4f38eed0f08cbfef2"
        },
        "date": 1796033029226,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 31768.734,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.298,
            "unit": "%"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "ea704c9310a8a9c445d4017284db24efc242aaef",
          "message": "Merge pull request #28 from Zanders214/dev\n\ndev to main",
          "timestamp": "2026-11-30T12:11:27+01:00",
          "tree_id": "b928d08e7009a1406eef7e2478dab3e71663ac58",
          "url": "https://github.com/Zanders214/pre-drop/commit/ea704c9310a8a9c445d4017284db24efc242aaef"
        },
        "date": 1796037214677,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 27622.479,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.259,
            "unit": "%"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "f0eb3f1565578e8ca7c2ed3d4cf2b0144e6ebb97",
          "message": "Merge pull request #29 from Zanders214/claude/review-fixes-restore-tail\n\nKeep a restore that hasn't loaded yet, and report the effects' real tail",
          "timestamp": "2026-11-30T12:14:40+01:00",
          "tree_id": "caabecee8b82cb2b73e8d5f8106dd804e59e6a41",
          "url": "https://github.com/Zanders214/pre-drop/commit/f0eb3f1565578e8ca7c2ed3d4cf2b0144e6ebb97"
        },
        "date": 1796037447764,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 34648.318,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.325,
            "unit": "%"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "f4d3c66179d840d55f970ad5975f0d940429df73",
          "message": "Merge pull request #30 from Zanders214/dev\n\ndev to main",
          "timestamp": "2026-11-30T12:14:52+01:00",
          "tree_id": "caabecee8b82cb2b73e8d5f8106dd804e59e6a41",
          "url": "https://github.com/Zanders214/pre-drop/commit/f4d3c66179d840d55f970ad5975f0d940429df73"
        },
        "date": 1796037478268,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 40288.026,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.378,
            "unit": "%"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "b9105f406a1ca79d7088b42db62da7f9195f12e2",
          "message": "Merge pull request #31 from Zanders214/claude/user-manual\n\nAdd the PreDrop user manual",
          "timestamp": "2026-11-30T19:43:05+01:00",
          "tree_id": "aa31f7f78233a623de79626fe98fce5d00b0a4cb",
          "url": "https://github.com/Zanders214/pre-drop/commit/b9105f406a1ca79d7088b42db62da7f9195f12e2"
        },
        "date": 1796064401292,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 40593.992,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.381,
            "unit": "%"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "4c2d375330ffd4b5702bec4567c4f6eb959a7aac",
          "message": "Merge pull request #32 from Zanders214/claude/preset-panel\n\nAdd a presets panel and arrows to the preset window",
          "timestamp": "2026-12-01T13:00:27+01:00",
          "tree_id": "f70f1bbbf5795e37f84d2650e155b296104cf4ab",
          "url": "https://github.com/Zanders214/pre-drop/commit/4c2d375330ffd4b5702bec4567c4f6eb959a7aac"
        },
        "date": 1796126563916,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 28803.884,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.27,
            "unit": "%"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "16404abf249c9f4236cc83d1d2245bc5ecbc539e",
          "message": "Merge pull request #33 from Zanders214/claude/preset-panel\n\nExplain closing the presets panel and when UPDATE and DELETE are off",
          "timestamp": "2026-12-01T13:26:57+01:00",
          "tree_id": "84136759a383e19e85b064d24b380ff4c3bc765b",
          "url": "https://github.com/Zanders214/pre-drop/commit/16404abf249c9f4236cc83d1d2245bc5ecbc539e"
        },
        "date": 1796128192209,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 29154.084,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.273,
            "unit": "%"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "a41d8bd26a8b79762349d6f892d36559e582978b",
          "message": "Merge pull request #34 from Zanders214/claude/sonar-fixes\n\nFix the open SonarCloud issues",
          "timestamp": "2026-12-01T13:49:27+01:00",
          "tree_id": "288b28189021063545c6e69cf2119b7296c22d98",
          "url": "https://github.com/Zanders214/pre-drop/commit/a41d8bd26a8b79762349d6f892d36559e582978b"
        },
        "date": 1796129574224,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 40344.622,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.378,
            "unit": "%"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "885edcb4aae9ceb37b0889b8dd1cf657065a26f6",
          "message": "Merge pull request #35 from Zanders214/claude/dazzling-perlman-2598dc\n\nRepaint only what a moving value changes in the editor",
          "timestamp": "2026-12-01T14:57:35+01:00",
          "tree_id": "2104d764ceb0a44d7e70a7fabaf324852ac80c61",
          "url": "https://github.com/Zanders214/pre-drop/commit/885edcb4aae9ceb37b0889b8dd1cf657065a26f6"
        },
        "date": 1796133690165,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 34538.157,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.324,
            "unit": "%"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "aa22bb705b340f64e4647eb4d9c3e1e467f310ff",
          "message": "Merge pull request #36 from Zanders214/claude/cheaper-rack-paint\n\nMake the Zanders rack keys, LEDs and legends cheaper to repaint",
          "timestamp": "2026-12-01T15:15:52+01:00",
          "tree_id": "76814c6c3e97773ef71ab6413b9c3c4b639f9363",
          "url": "https://github.com/Zanders214/pre-drop/commit/aa22bb705b340f64e4647eb4d9c3e1e467f310ff"
        },
        "date": 1796134709829,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 34665.443,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.325,
            "unit": "%"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "4ff9b183e4d8278714fbcdd8941dd15cf856fbf8",
          "message": "Merge pull request #37 from Zanders214/dev\n\ndev to main",
          "timestamp": "2026-12-01T15:36:45+01:00",
          "tree_id": "76814c6c3e97773ef71ab6413b9c3c4b639f9363",
          "url": "https://github.com/Zanders214/pre-drop/commit/4ff9b183e4d8278714fbcdd8941dd15cf856fbf8"
        },
        "date": 1796135978665,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 29046.904,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.272,
            "unit": "%"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "4753fbcce1d8c0e0983b81d1cfd0da72740485aa",
          "message": "Merge pull request #38 from ZandersAudio/claude/full-review-fixes\n\nFix the full review's findings",
          "timestamp": "2026-12-02T12:03:48+01:00",
          "tree_id": "9aae91713d8bb6aed9144bd91b0da4fddce94da6",
          "url": "https://github.com/ZandersAudio/pre-drop/commit/4753fbcce1d8c0e0983b81d1cfd0da72740485aa"
        },
        "date": 1796209681473,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 37885.82,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.355,
            "unit": "%"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "efbea4b0fb456e18e24eb874c1733572254c6a9e",
          "message": "Merge pull request #39 from ZandersAudio/dev\n\ndev to main",
          "timestamp": "2026-12-02T12:19:34+01:00",
          "tree_id": "9aae91713d8bb6aed9144bd91b0da4fddce94da6",
          "url": "https://github.com/ZandersAudio/pre-drop/commit/efbea4b0fb456e18e24eb874c1733572254c6a9e"
        },
        "date": 1796210546729,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 35279.427,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.331,
            "unit": "%"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "5d3bb7c5b8f1dc5f73669d357f1c6dd03fbbfcfe",
          "message": "Merge pull request #40 from ZandersAudio/claude/windows-installer\n\nAdd a Windows installer to the release",
          "timestamp": "2026-12-02T13:17:08+01:00",
          "tree_id": "15ac3a13c4008ce69f506e8b1b5e1dd35ee8bcf2",
          "url": "https://github.com/ZandersAudio/pre-drop/commit/5d3bb7c5b8f1dc5f73669d357f1c6dd03fbbfcfe"
        },
        "date": 1796213995008,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 31694.376,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.297,
            "unit": "%"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "4a6fc225dd4b1c50fa38c420b6092b3611f4d2e9",
          "message": "Merge pull request #41 from ZandersAudio/dev\n\ndev to main",
          "timestamp": "2026-12-02T13:42:38+01:00",
          "tree_id": "15ac3a13c4008ce69f506e8b1b5e1dd35ee8bcf2",
          "url": "https://github.com/ZandersAudio/pre-drop/commit/4a6fc225dd4b1c50fa38c420b6092b3611f4d2e9"
        },
        "date": 1796215552703,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 44988.743,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.422,
            "unit": "%"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "ac7d3d78866bc1f8315d2897f30ac0cd96a5b001",
          "message": "Merge pull request #42 from ZandersAudio/claude/installers-uninstall\n\nAdd a macOS uninstaller, keep the installer off other copies, run on macOS 10.13",
          "timestamp": "2026-12-02T16:21:44+01:00",
          "tree_id": "6e31f068efd9d913ff3dc7f2ceffcdbe61b1a767",
          "url": "https://github.com/ZandersAudio/pre-drop/commit/ac7d3d78866bc1f8315d2897f30ac0cd96a5b001"
        },
        "date": 1796225172191,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 36194.628,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.339,
            "unit": "%"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "70c61e0e207bdc279477f9b76098ed4c1834d45c",
          "message": "Merge pull request #43 from ZandersAudio/dev\n\ndev to main",
          "timestamp": "2026-12-02T17:37:37+01:00",
          "tree_id": "6e31f068efd9d913ff3dc7f2ceffcdbe61b1a767",
          "url": "https://github.com/ZandersAudio/pre-drop/commit/70c61e0e207bdc279477f9b76098ed4c1834d45c"
        },
        "date": 1796229648971,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 30332.019,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.284,
            "unit": "%"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "name": "ZandersAudio",
            "username": "ZandersAudio"
          },
          "committer": {
            "name": "ZandersAudio",
            "username": "ZandersAudio"
          },
          "id": "ac7d3d78866bc1f8315d2897f30ac0cd96a5b001",
          "message": "dev to main",
          "timestamp": "2026-12-02T00:21:39Z",
          "url": "https://github.com/ZandersAudio/pre-drop/pull/43/commits/ac7d3d78866bc1f8315d2897f30ac0cd96a5b001"
        },
        "date": 1796230285024,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 40386.852,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.379,
            "unit": "%"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "fde2ef8a75a748a5710a7e200c80ea01781106df",
          "message": "Merge pull request #44 from ZandersAudio/claude/protools-editor-width\n\nOpen the AAX editor wide enough to fill Pro Tools' plug-in window",
          "timestamp": "2026-12-03T18:55:11+01:00",
          "tree_id": "61458e181a3396375e6ce0c93bf2c7588c067f4a",
          "url": "https://github.com/ZandersAudio/pre-drop/commit/fde2ef8a75a748a5710a7e200c80ea01781106df"
        },
        "date": 1796320725904,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 31818.648,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.298,
            "unit": "%"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "8f872a9ab4ea8710414efa3e12d980c396c11fba",
          "message": "Merge pull request #45 from ZandersAudio/dev\n\ndev to main",
          "timestamp": "2026-12-03T19:15:20+01:00",
          "tree_id": "61458e181a3396375e6ce0c93bf2c7588c067f4a",
          "url": "https://github.com/ZandersAudio/pre-drop/commit/8f872a9ab4ea8710414efa3e12d980c396c11fba"
        },
        "date": 1796321904180,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 34788.971,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.326,
            "unit": "%"
          }
        ]
      }
    ]
  }
}
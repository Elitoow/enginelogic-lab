# EngineLogic Lab (Português)

**Lógica de controle de motor e simulação de ECU virtual.** EngineLogic Lab é um protótipo experimental recuperado. Esta candidata contém um núcleo C99 compartilhado, wrapper C++17, demonstração estática no navegador e testes numéricos automatizados.

> Experimento de software. Não é hardware ECU, firmware de produção, dispositivo de controle automotivo ou modelo de motor validado. Não foi validado em veículo, ECU real ou dinamômetro.

## Conteúdo

- Núcleo compartilhado C99 com validação de entradas/calibração, consulta de mapas de combustível e ignição, cálculos de saída e diagnósticos determinísticos.
- Wrapper de API C++17.
- Demonstração no navegador que usa o núcleo compilado em WebAssembly para cálculos de saída da ECU. JavaScript fornece um modelo virtual simplificado de motor/veículo e a interface.
- Testes C/C++, 60 vetores numéricos, testes de contrato/regressão WASM e ferramentas de comparação de paridade.
- Workflow manual do GitHub Pages. Ele não publica em push nem em pull request.

**Demonstração web:** [EngineLogic Lab no GitHub Pages](https://elitoow.github.io/enginelogic-lab/). O site foi publicado a partir da candidata revisada e exercitado no navegador. O GitHub Actions passou nos jobs nativo Windows e Linux GCC/WASM; veja a [execução do CI](https://github.com/Elitoow/enginelogic-lab/actions/runs/46277452023).

O experimento desktop Windows e sua calibração de exemplo foram omitidos desta primeira candidata: a interface não recebeu validação visual e a proveniência da calibração não foi confirmada. Eles permanecem no acervo privado.

## Executar a demonstração web

Na raiz do repositório, inicie qualquer servidor HTTP estático:

    python -m http.server 8000 --directory web-experience/dist

Abra `http://127.0.0.1:8000/`. A aplicação usa arquivos locais com caminhos relativos e não precisa de backend. Abrir por `file://` não é suportado porque os navegadores exigem HTTP(S) para buscar WebAssembly. Se o WASM não carregar, a página mostra erro e não usa o binário histórico como fallback.

## Compilar e testar o núcleo nativo

Requisitos: CMake 3.20+ e compilador C99/C++17.

    cmake -S core-cpp -B build
    cmake --build build --config Debug
    ctest --test-dir build -C Debug --output-on-failure

Para gerador de configuração única, configure com `-DCMAKE_BUILD_TYPE=Debug` e rode CTest sem `-C Debug`.

## Recompilar e testar WebAssembly

Requisitos: Clang/LLVM com `wasm-ld` e Node.js 22+. Emscripten e pacotes npm não são necessários.

No Linux/macOS com Bash:

    bash web-experience/build_wasm.sh

No Windows PowerShell 7, coloque `clang.exe` no `PATH` e execute:

    pwsh -NoProfile -File .\scripts\build-wasm.ps1

Execute as verificações WebAssembly e a comparação de paridade conforme os comandos de `.github/workflows/ci.yml`. O WASM incluído foi recompilado do núcleo C99 e da ponte incluídos. Usa memória linear fixa de 128 KiB e não tem imports.

## Comparação numérica relatada

A matriz revisada comparou 60 vetores entre C99 e WASM real em 18 campos de saída/estado, com tolerância absoluta `1e-5`; os 60 passaram e a maior diferença observada foi aproximadamente `3,71e-8`. C99 e C++17 passaram em 55 vetores comparáveis, também em 18 campos. Cinco entradas booleanas inválidas em formato inteiro não podem ser representadas pela API C++ `bool` e são indicadas como não aplicáveis. Isso comprova somente os vetores indicados, não uma validação exaustiva.

## Arquitetura

    Controles web -> modelo virtual JavaScript -> ponte WASM -> núcleo C99 compartilhado
    Wrapper C++17 --------------------------------> núcleo C99 compartilhado

Veja `docs/ARCHITECTURE.md`, `docs/NUMERIC_INPUT_CONTRACT.md` e `docs/TELEMETRY_PROTOCOL_V1.md`.

## Limitações

- Modelo de software simplificado; sem validação da física completa de motor ou veículo.
- Sem protocolo ECU real, I/O de hardware, integração veicular, bancada de motor ou dinamômetro.
- A paridade do núcleo cobre os 60 vetores documentados; não comprova compatibilidade com hardware nem segurança automotiva.
- O wrapper C++ não representa cinco entradas booleanas malformadas disponíveis como inteiros na interface C.
- `INVALID_OUTPUT` não foi reproduzido com vetores válidos.
- A aplicação desktop Windows não está incluída nesta versão e continua sem validação.
- O CI hospedado pelo GitHub e a publicação Pages passaram para a candidata revisada. O deploy é manual; o site publicado está no link acima.
- O material do projeto incluído está sob a licença MIT. As Actions do GitHub usadas no CI/Pages são externas e seguem os termos originais.

## Identidade e transparência do desenvolvimento

Nome histórico: PAVI ECU Lab PC1 / HF6. Nome público: EngineLogic Lab. Identidade atual: Elito Pavi / Beyond Systems.

Segundo relato do criador, o EngineLogic Lab foi desenvolvido sob sua direção, com programação assistida por IA em larga escala usando OpenAI Codex. Os snapshots recuperados do núcleo, wrapper, testes, arquivos web e WASM são idênticos byte a byte à candidata E.01 e vieram da candidata recuperada D.02. Os snapshots não preservam autoria Git, avisos de copyright por arquivo ou metadados de licença; não é possível mapear independentemente, linha a linha, a contribuição humana/IA nem todos os materiais de entrada. Documentação de release, scripts de preparação e validação, workflows e favicon também foram preparados com assistência de IA. Os arquivos desktop e a calibração cuja redistribuição não foi liberada foram excluídos.

## Histórico do projeto

- **Publicação:** repositório criado em 2026-11-29.
- **Linha de origem:** Derivado de snapshots privados anteriores (PAVI ECU Lab PC1 e HF1-HF6, pacotes ZIP com checksums, sem histórico Git). As datas originais desses snapshots não foram verificadas.
- **Último push verificado:** 2026-12-16. Estado: experimental.
- **Desenvolvimento e uso de IA:** A maior parte do código foi gerada com assistentes de IA (incluindo Codex, ChatGPT e Claude) sob a direção do autor; algumas partes foram escritas pelo autor. Não se reivindica autoria linha a linha. Contribuição do autor: requisitos, direção técnica, conhecimento do domínio, testes, avaliação de qualidade, integração e decisões.
- **Limites:** Experimental; limitações e resultados negativos estão documentados.

## Licença

Este projeto está licenciado sob a licença MIT. Consulte `LICENSE`. As Actions do GitHub referenciadas pelos workflows permanecem sujeitas aos termos de seus respectivos repositórios.

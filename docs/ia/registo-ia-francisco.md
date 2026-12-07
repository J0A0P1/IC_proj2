# Registo de uso de IA — Francisco (Trabalho 2, Parte II)

Formato do grupo: problema → o que a IA propôs → como verifiquei → estava certo? → o que mudei → o que aprendi.

## Codex — estudo do codec lossless (4 dezembro 2026)

- **Problema:** perceber o código existente da parte II e preparar a discussão.
- **O que a IA fez:** analisou o código e a documentação e preparou um guia sobre predição, Golomb adaptativo, contextos e YCoCg-R. O codec já existia; o seu código não foi alterado nesta sessão.
- **Como verifiquei:** a IA comparou a explicação com o código. A verificação incidiu sobre as correspondências identificadas entre a explicação e o código.
- **Estava certo?** A explicação acompanha o funcionamento geral do código; os testes de reconstrução complementam a leitura, mas não provam a correção em todos os casos possíveis.
- **O que mudei:** indiquei a localização do projeto e dos documentos e pedi uma explicação focada na minha parte.
- **O que aprendi:** a predição usa os pixels vizinhos para estimar o valor seguinte; codificar a diferença em relação à previsão pode reduzir o número de bits necessários.

## Codex — testes e comparação lossless (4 dezembro 2026)

- **Problema:** verificar a reconstrução e comparar o codec com PNG, JPEG-LS, JPEG-XL, zstd e xz em tamanho, tempo e memória.
- **O que a IA propôs:** o script `scripts/bench_lossless.py`, que executa os programas, verifica a reconstrução e regista os resultados por imagem em CSV.
- **Como verifiquei:** a IA executou o script nas 46 imagens, três vezes por método. O script comparou os ficheiros byte a byte para o nosso codec, zstd e xz; nos restantes, comparou dimensões, canais, valor máximo e pixels. Foram também executados testes sintéticos e `make`.
- **Estava certo?** As reconstruções passaram nos testes efetuados. A primeira versão do script não reconhecia um nome RAW com sublinhado; foi corrigida. Os tempos incluem o arranque dos programas e podem refletir diferenças de paralelismo.
- **O que mudei:** disponibilizei os datasets e instalei o JPEG-XL. O script foi ajustado para reconhecer os nomes RAW e permitir selecionar os codecs.
- **O que aprendi:** a comparação de pixels não confirma, por si só, a preservação dos cabeçalhos e de outros bytes; para isso é necessária uma comparação dos ficheiros. Repetir medições ajuda a reduzir a influência de variações pontuais nos tempos.

## Codex — análise das opções e dos requisitos (7 dezembro 2026)

- **Problema:** confirmar a fundamentação das opções do codec no livro e perceber os requisitos da parte II.
- **O que a IA propôs:** consultar as notas e o enunciado e medir o efeito das opções de cor e contexto nas mesmas imagens.
- **Como verifiquei:** disponibilizei as notas e o enunciado. A IA identificou nas notas os preditores e o código de Golomb e executou as experiências, alterando uma opção de cada vez. A verificação incidiu sobre as correspondências identificadas entre a explicação e o código.
- **Resultados:** face a RGB, YCoCg-R reduziu o bpp médio em 4,12% nas PPM e 12,48% nas Kodak. O ganho dos contextos variou entre 1,42% e 5,32%, consoante o conjunto.
- **Estava certo?** As notas confirmam os preditores e Golomb, mas não encontrei confirmação explícita para todos os detalhes da transformação de cor e dos contextos. A diferença nos resultados Kodak tem uma explicação plausível, mas a sua causa exata não foi demonstrada.
- **O que mudei:** disponibilizei o enunciado e as notas; com apoio da IA foram preparados resultados por imagem e um rascunho do relatório.
- **O que aprendi:** uma opção pode melhorar a compressão de forma diferente consoante as imagens; é importante medir o efeito e distinguir os resultados da explicação das suas causas.


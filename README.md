# Fluxo de desenvolvimento de um projeto STM32CubeIDE para **STM32F411CEU5** (BlackPill)

1. Criar projeto no [**STM32CubeMX**](https://dca.fee.unicamp.br/pub/docs/ea801/CodeIDE/stm32CubeMX_um1718_user_manual.pdf)
2. Configurar *clock* e periféricos no CubeMX
3. Gerar código-fonte de inicialização
4. Abrir o projeto no [**STM32CubeIDE 2.0.0**](https://dca.fee.unicamp.br/pub/docs/ea801/CodeIDE/um2609-stm32cubeide-user-guide-stmicroelectronics.pdf)
5. Implementar e documentar a lógica do projeto 
  - em arquivos próprios do projeto (recomendado), e/ou
  - apenas em áreas delimitadas por **`USER CODE`** nos arquivos gerados
6. Compilar e gerar o executável
7. Se necessário:
   - voltar ao CubeMX → reconfigurar → regenerar
   - retornar ao IDE → manter lógica do usuário preservada

---
## 🏗️ Criação do projeto no STM32CubeMX

### Novo projeto
1. Abra o **STM32CubeMX**
2. Vá em **New Project**
3. Em **MCU Selector**, busque por:
   - `STM32F411CEU6`

Selecione o microcontrolador e confirme (`Start Project`).  

### Configuração no CubeMX

Para projetos base, será mantido o *clock* padrão:

- **HSE = 16 MHz** como *clock* do sistema

🧩 No **Pinout & Configuration**:  
- Em **System Core > RCC**:
  - HSE: Enable (usar cristal externo)
  - LSE: Disable (se não usar `RTC`)  
  Sempre confira a *Clock Tree* após configurar o `RCC` para garantir que o microcontrolador esteja operando na frequência desejada (ex: 84MHz ou 100MHz para a linha F4).

- Em **System Core > SYS**: configure `Debug` e base de tempo
  - Debug: Serial Wire
  - Timebase Source: SysTick

- Em **System Core > GPIO**: configure os pinos ativados na interface visual. Defina funções de entrada (GPIO_Input) ou saída (GPIO_Output) dos pinos diretamente na interface. Organize as labels para facilitar a leitura do código.

- Em **System Core > `outros periféricos`**: Ative periféricos conforme a necessidade do projeto (ex: `ADC`, `TIMx`, `I2Cx`, `UARTx`) e verifique se não há conflitos de pinagem (marcados em vermelho).

🕒 No **Clock Configuration**:
- Use **HSI 16 MHz** como `SYSCLK`  
- Use PLL  

> ✅ O código base faz a seleção explícita do HSE via registradores.

📁 No **Project Manager**

- Project Name: (ex.: `hal_botoes_com_debouncer`)
- Project Location: pasta de *workspace*
- Application Structure: Basic
- Toolchain / IDE: **STM32CubeIDE** com `Generate under root` marcado

> 📌 **Nota (Estrutura de diretórios):**  
Para fins didáticos, nesta disciplina o STM32CubeMX será configurado para gerar os arquivos **na raiz do projeto** (*Generate under root*), facilitando a navegação e reduzindo a carga cognitiva inicial.  
> ⚠️ Em projetos profissionais, a estrutura padrão (**Core/Src**, **Core/Inc**) é recomendada por organização e escalabilidade.   
> 💡 Ao regenerar o código, edite apenas trechos protegidos por `/* USER CODE BEGIN/END */` para evitar sobrescritas.

- Abra **Code Generator**  
Marque (recomendado):
  - ✅ **Generate peripheral initialization as a pair of '.c/.h' files per peripheral** (modularização)
  - ✅ **Keep User Code when re-generating**
  - (opcional) ✅ **Delete previously generated files when not re-generated**

> ⚠️ O mais importante é:  
> **Keep User Code when re-generating**  
> Isso garante preservação do que estiver entre os marcadores USER CODE.

⚙️ Clique em **GENERATE CODE**.

O CubeMX criará na pasta de `Project Name` dentro do *workspace*:
- preferências locais `.settings`
- pasta de Drivers `Drivers/`
- `Inc/`
- `Src/`
- `Startup/.s`
- configuração do compilador `.cproject`
- ponte entre o projeto (STM32CubeIDE) e Eclipse `.project`
- ponte entre configurador visual (CubeMX) e código-fonte C `.mxproject`
- arquivo de configuração do CubeMX `.ioc`
- *linker* script `.ld`

🚀 Clique em **Open Project**. 

> ✅ **STM32CubeIDE** abrirá no *workspace* especificado, importará o projeto nele e exibirá a mensagem `Successfully imported the project ... into the workspace´. Confirme a ação com `OK`.

---
## 🧠 Implementação da lógica de aplicação no STM32CubeIDE

🖼️ Na perspectiva **C/C++**

O CubeMX gera nos arquivos *.h e *.c blocos como:

```c
/* USER CODE BEGIN Header */
/* USER CODE END Header */

/* USER CODE BEGIN ET */
/* USER CODE END ET */

/* USER CODE BEGIN PTD */
/* USER CODE END PTD */

/* USER CODE BEGIN PD */
/* USER CODE END PD */

/* USER CODE BEGIN PV */
/* USER CODE END PV */

/* USER CODE BEGIN 0 */
/* USER CODE END 0 */
```
Escreva o **seu** código exclusivamente entre as *tags* de usuário: `USER CODE BEGIN` e `USER CODE END`.

Para usar funções da API **HAL** (*Hardware Abstraction Layer*), consulte a [descrição de HAL *Firmware driver* API](https://dca.fee.unicamp.br/pub/docs/ea801/Blackpill/um1725-description-of-stm32f4-hal-and-lowlayer-drivers-stmicroelectronics-compressed.pdf#page=45).

**Não deixe de comentar o seu código seguindo o padrão [Doxygen](https://www.mitk.org/images/1/1c/BugSquashingSeminars%242013-07-17-DoxyReference.pdf).**

>**Regra de ouro**
>
>✅ Sempre implemente sua lógica apenas dentro dessas regiões.
>
>❌ Não modifique:  
> - startup
> - system clock
> - arquivos gerados automaticamente
> - funções init geradas fora de USER CODE
>
>Caso contrário, na próxima geração do CubeMX suas alterações >serão apagadas.

🔨 **Compilação e geração do executável**

Selecione o projeto e clique em:

Project → Build Project (🔨)

> Verifique se foi gerado:  
> - .elf
> - .bin (se configurado)
> - .hex (se configurado)
>
> ℹ️ Para gerar .bin e .hex automaticamente, configure:
```c
Project Properties → C/C++ Build → Settings → MCU Post build outputs
```
🐞 **Programação e depuração**

- Execução com depuração (Debug)  
  - Conecte ST-LINK
  - Clique em `Debug`

- Execução sem deputração (Run)  
  - Clique em `Run`

📝 **Geração de documentação**

1. Crie um projeto de documentação  
- Expanda o @ azul ([Eclox](https://marketplace.eclipse.org/content/eclox)) na barra de ferramentas superior e selecione `Build Doxyfile ...`
- Quando *doxyfile* não é detectado, o Eclox pergunta `Do you want to create a new doxyfile now?` Confirme `Yes` e prossiga configurando 
  - Parent folder: selecione a pasta (raíz) do projeto
  - Doxyfile name: tipicamente o nome do projeto. Se quiser usar um script já existente, entre na configuração `Advanced`.
- Clique em `Finish` e aparecerá o arquivo `nome_do_doxyfile`. Doxyfile com extensão `Doxyfile` na pasta do projeto. 

2. Abra `nome_do_doxyfile`. Doxyfile e preencha os campos com os dados do seu projeto na aba `Basic` da janela que se abre:
  - Project Name: `nome_do_projeto` entre as aspas 
  - Input directories: Clique em `Add` e selecione as pastas que contêm os arquivos cuja documentação deve ser gerada. Tipicamente, Src/Inc. Se quiser incluir a documentação dos drivers, adicione `Drivers`.   
  Se quiser varrer as subpastas, marque `Scan recursively`
  - Output Directory: use o botão `Browse ...` para selecionar a pasta de saída. Tipicamente, usa-se a pasta `docs/` que deve ser adicionada antes com o arquivo `.gitkeep` incluído. 
  - Mode: selecione `all entities` e `C`
  - Output Formats: selecione apenas `HTML` e `with frames and navigation tree`.
  - Diagrams to Generate: selecione `Use dot tool from the Graphviz package to generate:` para geração de árvores de dependência entre arquivos (Tanto [`Graphviz`](https://graphviz.org/) quanto [`mscgen`](https://www.mcternan.me.uk/mscgen/) são instalados nas máquinas do LE-14 e LE-30).

3. Chaveie para a aba `Advanced` e configure os caminhos dos aplicativos `Graphviz` e `mscgen`  
  mscgen Path: `pasta_que_contém_mscgen.exe`  
  HAVE DOT: Yes  
  DOT Path: `caminho_completo_da_pasta_bin`  

> Na fase inicial, é útil mostrar tudo que o Doxygen conseguiu extrair do código:  
  EXTRACT_ALL = Yes  
> No entanto, prefere-se `NO` que mostra apenas o que está efetivamente documentado.

4. Salve as atualizações.

5. Gere a documentação HTML, clicando no @ azul da barra de ferramenta superior.  
O Eclox executará o Doxygen e criará a documentação HTML na pasta `docs/`.

6. Abra a documentação no navegador
  - Abra o `Project Explorer` e localize o arquivo:  
  .../docs/html/index.html
  - Selecione o arquivo e abra-o com um navegador (Firefox, Chromo)

7. Dicas importantes para projetos STM32
  - Evite documentar a HAL inteira: Se você incluir Drivers/STM32F4xx_HAL_Driver, a doc fica gigante.  
  **Sugestão**: Documente apenas Src/Inc e seus arquivos extras (ex.: App/)
  - Garanta que seus comentários estejam no padrão  
  
---
## 🧩 Linguagem HAL no Ecossistema STM32CubeIDE

A [***Hardware Abstraction Layer* (HAL)**](https://dca.fee.unicamp.br/pub/docs/ea801/Blackpill/um1725-description-of-stm32f4-hal-and-lowlayer-drivers-stmicroelectronics-compressed.pdf#page=45) é uma biblioteca de *software* desenvolvida pela STMicroelectronics para facilitar a programação de microcontroladores da família **STM32**.

Ela faz parte do ecossistema de desenvolvimento composto por:

- [**STM32CubeIDE**](https://dca.fee.unicamp.br/pub/docs/ea801/CodeIDE/um2609-stm32cubeide-user-guide-stmicroelectronics.pdf) — ambiente de desenvolvimento integrado (IDE).
- [**STM32CubeMX**]((https://dca.fee.unicamp.br/pub/docs/ea801/CodeIDE/stm32CubeMX_um1718_user_manual.pdf)) — ferramenta gráfica de configuração de *hardware*.

A HAL fornece **funções em linguagem C que abstraem o acesso direto aos registradores**, permitindo que o desenvolvedor programe periféricos utilizando **interfaces padronizadas e portáveis**.

A HAL foi projetada com base em três princípios principais:

- **Abstração de *Hardware***: Em vez de manipular registradores diretamente, utilizam-se funções de biblioteca para garantir portabilidade entre modelos STM32, reduzir erros e melhorar a legibilidade. Uma única chamada encapsula diversas operações de baixo nível, como no exemplo abaixo:
```c
HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET);
```
- **Padronização de *Drivers***: Todos os periféricos seguem um padrão semelhante de API. Esse padrão facilita o aprendizado e permite reutilização de código.

| Periférico | Inicialização      | Operação Bloqueante (*Polling*) | Operação Não-Bloqueante (Interrupção) | Operação DMA |
|------------:|----------|------------|--------|----------|
| [GPIO](https://dca.fee.unicamp.br/pub/docs/ea801/Blackpill/um1725-description-of-stm32f4-hal-and-lowlayer-drivers-stmicroelectronics-compressed.pdf#page=446)           | HAL_GPIO_Init() | HAL_GPIO_WritePin() | HAL_GPIO_TogglePin() |
| [UART](https://dca.fee.unicamp.br/pub/docs/ea801/Blackpill/um1725-description-of-stm32f4-hal-and-lowlayer-drivers-stmicroelectronics-compressed.pdf#page=1150)        | HAL_UART_Init()    | HAL_UART_Master_Transmit()        | HAL_UART_Master_Transmit_IT() |HAL_UART_Master_Transmit_DMA()  |
| [SPI](https://dca.fee.unicamp.br/pub/docs/ea801/Blackpill/um1725-description-of-stm32f4-hal-and-lowlayer-drivers-stmicroelectronics-compressed.pdf#page=1030)         | HAL_SPI_Init()     | HAL_SPI_Master_Transmit()   | HAL_SPI_Master_Transmit_IT() |HAL_SPI_Master_Transmit_DMA()  |
| [I2C](https://dca.fee.unicamp.br/pub/docs/ea801/Blackpill/um1725-description-of-stm32f4-hal-and-lowlayer-drivers-stmicroelectronics-compressed.pdf#page=519)         | HAL_I2C_Init() | HAL_I2C_Master_Transmit() | HAL_I2C_Master_Transmit_IT() | HAL_I2C_Master_Transmit_DMA() |
| [ADC](https://dca.fee.unicamp.br/pub/docs/ea801/Blackpill/um1725-description-of-stm32f4-hal-and-lowlayer-drivers-stmicroelectronics-compressed.pdf#page=56) | HAL_ADC_Init() | HAL_ADC_Start() | HAL_ADC_Start_IT() | HAL_ADC_Start_DMA() |
|[*Timer*](https://dca.fee.unicamp.br/pub/docs/ea801/Blackpill/um1725-description-of-stm32f4-hal-and-lowlayer-drivers-stmicroelectronics-compressed.pdf#page=1059) | HAL_TIM_Base_Init() | HAL_TIM_Base_Start() | HAL_TIM_Base_Start_IT() | HAL_TIM_Base_Start_DMA() |

- **Separação entre Configuração e Aplicação**: O fluxo de desenvolvimento se inicia na **STM32CubeMX** para configuração gráfica do *hardware* e geração automática de código, seguido pela implementação da aplicação no **STM32CubeIDE**. A estrutura do projeto é organizada em duas camadas principais: a *Core*, que concentra a lógica da aplicação, e a *Drivers*, responsável pela interface com o *hardware* via bibliotecas HAL e CMSIS. **As funções de inicialização de periféricos são geradas automaticamente**.

Apesar dessas facilidades, o desenvolvedor deve compreender:  
- funcionamento dos periféricos  
- estrutura das interrupções  
- organização modular do *software*.  

Esses conhecimentos são fundamentais para o desenvolvimento de sistemas embarcados robustos, portáveis e reutilizáveis.

###  ⚙️ Principais Elementos da HAL 
- **Macros**: A HAL utiliza extensivamente macros em C para simplificar operações de baixo nível. Esses elementos estruturais são usados para habilitar *clocks*, manipular *flags*, configurar interrupções e acessar *bits* específicos. Seus nomes geralmente começam com sublinhados, como em `__HAL`, uma convenção adotada para evitar conflitos de escopo com variáveis ou funções definidas pelo usuário. No exemplo abaixo, a primeira macro habilita o *clock* do GPIOB e a segunda verifica a *flag* `UART_FLAG_RXNE`.
```c
__HAL_RCC_GPIOB_CLK_ENABLE();
__HAL_UART_GET_FLAG(&huart2, UART_FLAG_RXNE);
```
Para permitir acesso direto aos campos dos registradores em aplicações de alto desempenho, a HAL também fornece macros fundamentais, como `SET_BIT(REG, BIT)` e `CLEAR_BIT(REG, BIT)`. A primeira utiliza o operador OR para colocar um *bit* específico em nível lógico alto sem alterar os demais *bits* do registrador. Já a segunda usa uma combinação de AND com o complemento de *bit* (NOT) para limpar apenas a posição desejada.
    
- **Estruturas de Configuração (*Handles*)**: Cada periférico possui uma estrutura de configuração chamada *handle*. Ela funciona como um “espelho” lógico do periférico em RAM, reunindo em um único objeto o endereço base dos registradores do periférico e variáveis de controle de *software*. Entre seus campos estão o estado atual do periférico (por exemplo, pronto, ocupado ou erro), *buffers* de transmissão e recepção e subestruturas de configuração (como *baud rate* ou polaridade). [UART_HandleTypeDef](https://dca.fee.unicamp.br/pub/docs/ea801/Blackpill/um1725-description-of-stm32f4-hal-and-lowlayer-drivers-stmicroelectronics-compressed.pdf#page=1150) e [TIM_HandleTypeDef](https://dca.fee.unicamp.br/pub/docs/ea801/Blackpill/um1725-description-of-stm32f4-hal-and-lowlayer-drivers-stmicroelectronics-compressed.pdf#page=608) são exemplos de *handles*. Dessa forma, o *software* pode consultar rapidamente o estado e os parâmetros de operação do periférico por meio dessa estrutura, sem precisar acessar diretamente os registradores em todas as verificações, o que simplifica a implementação de máquinas de estado e melhora a organização e a eficiência do código.

O *handle* é o primeiro argumento de praticamente todas as funções da HAL. Como essas funções são **reentrantes**, o mesmo código pode controlar diferentes periféricos, como UART1 e UART2, bastando passar o *handle* correspondente. Além disso, as funções recebem apenas o **ponteiro** para a estrutura (tipicamente 4 *bytes*), e não a estrutura completa, que pode ter dezenas de *bytes*. Essa escolha evita cópias desnecessárias para a pilha (*stack*), economizando memória e ciclos de CPU, e permite que a função modifique diretamente a estrutura original, fazendo com que as mudanças de estado persistam globalmente no sistema.

- ***Callbacks***: Um conceito importante da HAL é o uso de elementos de programação orientada a eventos, denominados *callbacks*. O tratamento de eventos de periféricos segue uma **arquitetura em camadas baseada em *callbacks***, que separa o código de infraestrutura do código específico da aplicação. Muitos periféricos de microcontroladores podem gerar **interrupções de *hardware* (IRQ – *Interrupt Requests*)**, permitindo implementar concorrência baseada em eventos. Nesse modelo, o processador pode executar o fluxo principal do programa enquanto os periféricos operam **em paralelo**. Assim, quando ocorre um evento em um periférico, o controle é transferido para o mecanismo de tratamento de interrupções por meio de **rotinas de serviço** (ISR – *Interrupt Service Routines*).

Em projetos baseados na HAL do STM32, esse mecanismo de tratamento de interrupções é organizado de forma específica. As rotinas de serviço de interrupção não são implementadas diretamente pelo desenvolvedor. Elas são geradas automaticamente pelo STM32CubeMX e têm como principal função chamar as rotinas apropriadas do ***driver* HAL** associadas ao periférico que gerou a interrupção. O *driver* HAL então realiza o tratamento genérico do evento e, ao final desse processamento, invoca um ***callback* da aplicação**. É nesse *callback* que o programador define o comportamento específico do sistema em resposta ao evento ocorrido. Assim, o fluxo de tratamento em STM32 HAL segue a seguinte arquitetura:
```text
  Evento de hardware
        ↓
  Controlador de interrupções (NVIC)
        ↓
  Rotina de serviço de interrupção (IRQ Handler = ISR)
        ↓
  Driver HAL
        ↓
  Callback da aplicação
 ``` 
Essa organização permite que o desenvolvedor não precise manipular diretamente registradores de interrupção ou detalhes de baixo nível do *hardware*, concentrando seu trabalho apenas na definição da lógica da aplicação dentro do corpo das funções de *callback*. Dessa forma, o código se torna mais modular, legível e portátil. Outro aspecto importante do tratamento de interrupções é a limpeza das *flags* de interrupção (*interrupt flags*), que indicam ao *hardware* que o evento já foi tratado. Caso essas *flags* não sejam limpas, a mesma interrupção pode continuar sendo disparada repetidamente. Em geral, essa limpeza é realizada automaticamente dentro das rotinas do *driver* HAL. Entretanto, em alguns casos específicos, o próprio *callback* da aplicação pode incluir ações adicionais necessárias para preparar o sistema para o próximo evento, como reiniciar uma recepção, rearmar um periférico ou executar alguma etapa complementar de controle.

>⚠️ **Atenção**  
>Nem todos os eventos possuem *callbacks* implementados na HAL, e nem todos os campos dos registradores possuem macros disponíveis nessa camada de abstração. Em alguns casos, será necessário manipular diretamente o *handler* de interrupção, realizando acessos aos registradores do periférico ou até mesmo à estrutura de dados do *handle* correspondente.
>
>Outro ponto importante é que a documentação sobre o que cada rotina de serviço da HAL faz antes e depois da execução de um *callback* costuma ser limitada. O **uso do depurador**, acompanhando o fluxo de controle da execução, tem se mostrado uma boa estratégia para identificar quais registradores são manipulados e em que momento dentro do tratamento da interrupção pelo *driver* da HAL.

### 📁 Organização do Código 
No ecossistema de desenvolvimento com o STM32CubeMX, a organização do código é baseada em **seções protegidas**, delimitadas por comentários como 
```c
/* USER CODE BEGIN */ 
/* USER CODE END */
```
Qualquer código inserido nessas regiões é preservado quando o projeto é regenerado, funcionando como a zona segura para a lógica do desenvolvedor. 

Para esta disciplina, é recomendada uma **modularização completa**, em que cada periférico possua seu próprio par de arquivos `.c` e `.h` (por exemplo, `sensor_handler.c/h`), mantendo o `main.c` limpo e responsável apenas pela orquestração da inicialização do sistema. O `main.c` gerado normalmente contém apenas as chamadas de inicialização de baixo nível, como 
```c
HAL_Init()
SystemClock_Config()
MX_GPIO_Init() e outras inicializações dos periféricos necessários
``` 
cabendo ao desenvolvedor complementar o `while(1)` com chamadas às funções de processamento implementadas nos módulos criados. 

Os ***handlers* de periféricos** são definidos automaticamente nos arquivos `.c` correspondentes (onde a memória é alocada) e tornados visíveis a outros módulos por meio da diretiva `extern` no arquivo `.h` correspondente, como em `extern [ADC_HandleTypeDef](https://dca.fee.unicamp.br/pub/docs/ea801/Blackpill/um1725-description-of-stm32f4-hal-and-lowlayer-drivers-stmicroelectronics-compressed.pdf#page=58) hadc1;`, evitando duplicação de definições e garantindo que todos os módulos utilizem a mesma instância de controle. 

Já as **funções de *callback*** (como `HAL_GPIO_EXTI_Callback`) devem ser implementadas, preferencialmente, nos arquivos de *driver* associados ao periférico, sejam eles criados pelo desenvolvedor ou gerados pelo CubeMX, e não no arquivo `stm32f4xx_it.c`. Esse arquivo, assim como o `main.c`, deve ser modificado apenas nas regiões protegidas e somente quando for estritamente necessário para o roteamento de interrupções ou o tratamento de *flags* específicas. No entanto, considerando que as aplicações desenvolvidas nesta disciplina são simples e envolvem poucos periféricos, será aceitável implementar funções de *callback* diretamente na região protegida do arquivo `main.c`, evitando a necessidade de modificar ou documentar outros arquivos que permaneceriam inalterados:
```c
/* USER CODE BEGIN 4 */ 
/* USER CODE END 4 */
```
### 📦 Reuso de Código com Bibliotecas Estáticas

Em projetos embarcados é comum reutilizar módulos por meio de **bibliotecas estáticas**, que contêm código previamente compilado. Isso permite a reutilização entre projetos, o encapsulamento de código e a redução do tempo de compilação.

Na placa do Bit Dog Lab, há dois periféricos de exibição, mais especificamente [**OLED**](http://wiki.sunfounder.cc/index.php?title=OLED-SSD1306_Module) e [**NeoPixel**](https://www.thevfdcollective.com/blog/stm32-and-sk6812-rgbw-led), que demandam um **pré-processamento** do conteúdo a ser exibido antes de enviá-lo aos periféricos. Para promover a prática de **reuso de código por meio de bibliotecas estáticas** em projetos de sistemas embarcados, foi implementada a biblioteca estática:
```c
libhal_BDL_Library.a
```
Para **construir** essa biblioteca no repositório local, basta clonar [a pasta do GitLab](https://gitlab.unicamp.br/teaching/bitdoglab/blackpill/hal/), atualizar os caminhos dos arquivos-cabeçalho (*include*) e construir o projeto (Project Build), como se faz com projetos executáveis, do projeto/da pasta hal_BDL_Library.

Para **usar** a biblioteca num outro projeto, deve-se adicionar nesse projeto
1. o caminho da pasta de `includes` em
```text
Project → Properties
C/C++ Build Settings → MPU/MCU GCC Compiler → Include paths
Include paths 
```
2. a biblioteca `hal_BDL_Libary` (sem prefixo `lib` e sufixo `.a`) em
```text
Project → Properties
C/C++ Build Settings → MPU/MCU GCC Linker → Libraries
Libraries 
```
3. o caminho da pasta da biblioteca em 
```text
Project → Properties
C/C++ Build Settings → MPU/MCU GCC Linker → Libraries
Library search path 
``` 
### 📝 Documentação do Código

Para produzir uma documentação de código clara e eficiente, o primeiro passo é garantir que o próprio código esteja bem organizado e legível, com nomes de funções e variáveis significativos e comentários quando necessário. A partir dessa base, a documentação pode ser gerada e refinada de forma muito mais simples.

Como ponto de partida, utilizem um *script* de geração de documentação disponível nos projetos-exemplo do [repositório GitLab](https://gitlab.unicamp.br/teaching/bitdoglab/blackpill). Copiem esse *script* para a raiz da pasta do projeto atual e renomeiem o arquivo para refletir o nome do projeto em que estão trabalhando. Em seguida, atualizem o conteúdo do *script* ajustando as informações específicas do projeto, como o nome do projeto, além dos caminhos para as ferramentas [Graphviz](https://graphviz.org/) e [mscgen](https://www.mcternan.me.uk/mscgen/), que são utilizadas para gerar diagramas na documentação.

Com o código bem estruturado, vocês também podem utilizar um *chatbot* como apoio para transformar descrições técnicas em texto de documentação. Por exemplo, é possível fornecer o código de uma função e pedir que ele gere uma descrição detalhada do seu funcionamento, parâmetros e retorno. O nível de detalhe pode ser ajustado conforme a necessidade do projeto. Esse material serve como base inicial e depois deve ser revisado e refinado manualmente para garantir precisão e clareza.

Após gerar a documentação com o clique em <span style="color:blue">@</span>, não deixem de verificar o resultado final em HTML. Naveguem pelas páginas geradas, confirmem se as funções estão corretamente descritas, se os diagramas foram criados adequadamente e se os *links* entre seções funcionam como esperado. Essa revisão final é importante para garantir que a documentação realmente ajude outras pessoas a entender o funcionamento do seu projeto.

### 🧾 Versionamento

Em projetos embarcados, o versionamento deve ser iniciado desde o começo do desenvolvimento para garantir rastreabilidade, colaboração e segurança do código. A ferramenta mais utilizada para esse fim é o [Git](https://git-scm.com/), um sistema de controle de versão distribuído. No STM32CubeIDE, o `Git` está integrado por meio do *plugin* `EGit`, permitindo que as principais operações de versionamento sejam executadas diretamente no ambiente de desenvolvimento.

Dentro do IDE, alguns módulos interativos auxiliam na gestão do repositório. O **Git Repositories** é o painel responsável por mostrar todos os repositórios `Git` presentes no *workspace*, incluindo suas *branches*, histórico de *commits* e conexões com repositórios remotos, permitindo navegar pela estrutura do projeto versionado. O **Git Staging** é utilizado para preparar alterações antes de criar um *commit*; nele o desenvolvedor seleciona quais arquivos modificados serão incluídos no próximo registro de versão. O **Git Reflog** apresenta um histórico interno das movimentações do repositório local, como mudanças de *branch*, *resets* e *commits* recentes, sendo útil para recuperar estados anteriores do projeto. O **Git Interactive Rebase** permite reorganizar, editar, combinar ou remover *commits* no histórico antes de enviá-los ao repositório remoto, facilitando a manutenção de um histórico mais limpo e organizado. Já o **Git Tree Compare** possibilita comparar diferentes versões do código, por exemplo, entre *branches*, *commits* ou o estado atual do projeto, destacando as diferenças entre arquivos e diretórios.

Um procedimento padrão de trabalho começa pela clonagem do repositório remoto. No STM32CubeIDE, o usuário acessa a perspectiva **Git Repositories**, seleciona a opção de clonagem de repositório (clique no ícone `Clone a Git repository`, um ícone de repositório com seta, ou clique com o botão direito dentro do painel e selecione `Clone a Git Repository`) e informa a URL do repositório remoto. Após a autenticação (usuário e senha/token), escolhe-se o diretório local onde o repositório será armazenado. Mantenha o restante dos campos com os valores padrão. Concluída a clonagem, o projeto passa a existir localmente e pode ser importado ou aberto no *workspace* do IDE.

Para incluir um projeto desenvolvido no STM32CubeIDE dentro desse repositório, cria-se o projeto normalmente ou copia-se a pasta do projeto STM32 para dentro da pasta do repositório clonado. Em seguida, no painel **Git Staging**, os novos arquivos aparecem como *untracked*. O desenvolvedor então adiciona esses arquivos à área de *staging*, escreve uma mensagem descritiva e realiza o *commit*, registrando a primeira versão do projeto no histórico local.

Durante o desenvolvimento, cada conjunto relevante de alterações deve ser adicionado ao *staging* e registrado com novos *commits*, mantendo o histórico organizado. Periodicamente, ou quando uma funcionalidade estiver concluída, utiliza-se o comando *push* para enviar os *commits* locais ao repositório remoto. Esse fluxo, modificar arquivos, adicionar ao *staging*, realizar *commit* e executar *push*, constitui o ciclo básico de versionamento, garantindo que o progresso do projeto embarcado seja documentado e sincronizado com o repositório compartilhado.

> 💡 **Dica — Criando um Personal Access Token (PAT) no GitLab**
>
> Para autenticação via HTTPS em operações Git, crie um **Personal Access Token (PAT)**:
>
> 1. Acesse **User Settings → Personal Access Tokens** no GitLab.
> 2. Defina um **nome** e um **prazo de expiração** para o *token*.
> 3. Marque os escopos necessários (geralmente `read_repository` e `write_repository`).
> 4. Clique em **Create personal access token**.
> 5. Copie o *token* gerado imediatamente — ele não será exibido novamente.
>
> Esse *token* pode ser usado no lugar da senha ao executar operações como `git clone`, `git pull` e `git push`.
> 
> ⚠️ **Alerta**: Sempre prefira gerar e usar *tokens* apenas em máquinas pessoais ou ambientes controlados, e revogá-los caso haja suspeita de exposição.

### ✅ Boas Práticas no Uso da HAL

- Separar código de aplicação e *drivers*.  
- Evitar modificar código gerado automaticamente.  
- Utilizar regiões `USER CODE`.   
- Preferir interrupções a *polling* quando possível.  
- Criar bibliotecas reutilizáveis para *drivers* próprios.  
---
## 🛠️ *Troubleshooting* (problemas comuns)

- “Minhas alterações sumiram após Generate Code”  
Você alterou código fora de /* USER CODE BEGIN */  
**Solução**: mover lógica para blocos USER CODE ou arquivos próprios

- “CubeIDE não acha headers CMSIS”  
*Drivers* não foram gerados corretamente. 
**Solução**: Confirme se o CubeMX gerou Drivers/CMSIS. Verifique includes do projeto

- “Clock errado / *delay* errado”    
SYSCLK_HZ precisa refletir o *clock* real  
**Solução**: Se mudar *clock* no CubeMX (PLL etc.), atualize SYSCLK_HZ ou passe a usar SystemCoreClock

---
## 📚 Referências

- [HAL System Driver](https://dca.fee.unicamp.br/pub/docs/ea801/Blackpill/um1725-description-of-stm32f4-hal-and-lowlayer-drivers-stmicroelectronics-compressed.pdf#page=45)  
- [STM32CubeMX for STM32 configuration
and initialization C code generation](https://dca.fee.unicamp.br/pub/docs/ea801/CodeIDE/stm32CubeMX_um1718_user_manual.pdf)  
- [STM32CubeIDE user guide](https://dca.fee.unicamp.br/pub/docs/ea801/CodeIDE/um2609-stm32cubeide-user-guide-stmicroelectronics.pdf)
---
📎 **Nota**

Este projeto foi desenvolvido com fins didáticos, para uso em atividades de laboratório e estudos introdutórios de sistemas embarcados.  
Contou com o suporte de IA para o aprimoramento da redação técnica e organização dos procedimentos.  


// Java Scanner errors: nextInt() needs a Scanner variable
int count = 5;
int a = count.nextInt();
int b = reader.nextInt();
Scanner sc = new Scanner(System.in);
int c = sc;
System.out.println(sc);

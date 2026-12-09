// test-run   Java input with Scanner, inside a class
import java.util.Scanner;

public class Main {
    public static void main(String[] args) {
        Scanner sc = new Scanner(System.in);
        int n = sc.nextInt();
        double sum = 0.0;
        int i = 0;
        while (i < n) {
            sum = sum + sc.nextDouble();
            i = i + 1;
        }
        boolean show = sc.nextBoolean();
        if (show) {
            System.out.println("average:");
            System.out.println(sum / n);
        }
    }
}
